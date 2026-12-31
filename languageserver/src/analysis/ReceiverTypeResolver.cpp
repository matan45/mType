#include "ReceiverTypeResolver.hpp"

#include "AstPositionIndex.hpp"
#include "CompletionScope.hpp"
#include "DeclaredTypes.hpp"
#include "ImplicitObjectClass.hpp"
#include "TypeHierarchy.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../mType/ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../mType/ast/nodes/expressions/CastExpression.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/NewNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/ForEachNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/environment/registry/FieldDefinition.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceDefinition.hpp"

#include <optional>
#include <unordered_set>
#include <vector>

namespace mtype::lsp {

namespace {

// Strip outer array wrappers to get the "innermost" class name (matches the
// way DocumentManager keys symbolLocations).
std::string baseName(const types::UnifiedTypePtr& ut) {
    if (!ut) return {};
    types::UnifiedTypePtr cur = ut;
    while (cur && cur->isArray()) {
        cur = cur->getElementType();
    }
    if (!cur) return {};
    return cur->getName();
}

// MYT-425 / MYT-496 — apply the declaring type's generic bindings (Box's
// {T: "Int"} from `IntBox extends Box<Int>` or from a `Box<Int>` receiver).
// LSP-built types are `classType("T")`, not GenericParameter nodes, so
// UnifiedType::substitute would be a no-op; analysis::substituteTypeArgs
// replaces by name, through nested arguments (`List<T>` -> `List<Int>`).
types::UnifiedTypePtr substituted(const types::UnifiedTypePtr& type,
                                  const analysis::TypeArgMap& typeArgs) {
    return analysis::substituteTypeArgs(type, typeArgs);
}

// Field type of `owner.member` through the hierarchy. Static access looks
// at the owner's statics first, then falls back to instance fields
// (MYT-358 parity); instance access walks inherited instance fields.
types::UnifiedTypePtr memberFieldType(const environment::Environment& env,
                                      const std::string& owner,
                                      const std::string& member,
                                      bool preferStatic) {
    const analysis::TypeHierarchy hierarchy(env);
    std::optional<analysis::FieldHit> hit;
    if (preferStatic) hit = hierarchy.fieldNamed(owner, member, analysis::MemberScope::Static);
    if (!hit) hit = hierarchy.fieldNamed(owner, member, analysis::MemberScope::Instance);
    if (!hit || !hit->field) return nullptr;
    return substituted(hit->field->getUnifiedType(), hit->typeArgs);
}

// MYT-359 — qualified `Class::staticField` form. `parseScopeResolution`
// (ExpressionParser.cpp:637) collapses `Audio::sndChord` to a single
// `VariableNode("Audio::sndChord")` whenever it isn't followed by `(`,
// so chains like `Audio::sndChord.play()` and `App::outer.inner.play()`
// both surface here with a `::` in the name. Split at the last `::`,
// resolve the LHS as a class, and look up the RHS as a static field
// (falling back to instance fields for parity with MYT-358).
types::UnifiedTypePtr qualifiedStaticFieldType(const environment::Environment& env, const std::string& name) {
    const auto sep = name.rfind("::");
    if (sep == std::string::npos) return nullptr;
    return memberFieldType(env, name.substr(0, sep), name.substr(sep + 2), /*preferStatic=*/true);
}

// Top-level / global variable registered in the environment (rare).
types::UnifiedTypePtr globalVariableType(const environment::Environment& env, const std::string& name) {
    auto v = env.findVariable(name);
    if (!v) return nullptr;
    if (auto ut = v->getUnifiedType()) return ut;
    if (!v->getClassName().empty()) return analysis::unifiedTypeFromTypeName(v->getClassName());
    return nullptr;
}

// `this` is the enclosing class itself, `Node<T>` in `class Node<T>`, as the
// compiler types it; `super` keeps the `extends` clause's
// arguments (MYT-496: `Box<Int>`) so the parent's members substitute, and no
// `extends` means the implicit Object. Null when there's no enclosing class.
types::UnifiedTypePtr thisOrSuperType(const ast::nodes::classes::ClassNode* cls, const std::string& name) {
    if (!cls) return nullptr;
    if (name == "this") {
        std::vector<types::UnifiedTypePtr> own;
        for (const auto& parameter : cls->getGenericParameters()) {
            own.push_back(types::UnifiedType::classType(parameter.name));
        }
        return types::UnifiedType::classType(cls->getClassName(), own);
    }
    if (cls->hasParentClass()) return analysis::unifiedTypeFromTypeName(cls->getParentClassName());
    return types::UnifiedType::classType(analysis::kObjectClassName);
}

// MYT-497 — which fields a bare name inside `callable` can reach, as the
// compiler decides it (ExpressionCompiler::compileVariable): instance fields
// only from instance methods and constructors, statics from anywhere. None
// when `callable` isn't a member of `cls` (a free function below the class).
enum class FieldContext { None, Static, Instance };

FieldContext fieldContextOf(const ast::nodes::classes::ClassNode& cls, const ast::ASTNode* callable) {
    if (!callable) return FieldContext::None;
    for (const auto& member : cls.getMethods()) {
        if (member.get() != callable) continue;
        auto* method = dynamic_cast<const ast::nodes::classes::MethodNode*>(callable);
        return method && method->getIsStatic() ? FieldContext::Static : FieldContext::Instance;
    }
    for (const auto& ctor : cls.getConstructors()) {
        if (ctor.get() == callable) return FieldContext::Instance;
    }
    return FieldContext::None;
}

// findEnclosingClass / findEnclosingCallable are line-based, so script code
// written below the last class still "belongs" to that class's last method.
// False once the next top-level statement after `cls` starts at or before
// the (1-based) cursor line.
bool insideClassExtent(const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
                       const ast::nodes::classes::ClassNode& cls, int astLine) {
    auto check = [&](const std::vector<std::unique_ptr<ast::ASTNode>>& statements) -> std::optional<bool> {
        for (std::size_t i = 0; i < statements.size(); ++i) {
            if (statements[i].get() != &cls) continue;
            return i + 1 == statements.size() || statements[i + 1]->getLocation().getLine() > astLine;
        }
        return std::nullopt;
    };
    for (const auto& root : roots) {
        if (auto* program = dynamic_cast<const ast::nodes::statements::ProgramNode*>(root.get())) {
            if (auto inside = check(program->getStatements())) return *inside;
        }
    }
    return check(roots).value_or(true);
}

// One walk up the class chain, per level statics first, then instance fields
// when they're reachable — the compiler's order, inherited statics included
// (TypeHierarchy::fields(Static) covers the receiver class only).
std::optional<analysis::FieldHit> visibleFieldHit(const analysis::TypeHierarchy& hierarchy,
                                                  const std::string& className,
                                                  const std::string& name,
                                                  bool instanceVisible) {
    std::optional<analysis::FieldHit> found;
    hierarchy.forEachClass(className, [&](const analysis::ClassLink& link) {
        const auto& cls = *link.cls;
        auto stat = cls.getStaticFields().find(name);
        if (stat != cls.getStaticFields().end() && stat->second) {
            found = analysis::makeFieldHit(cls.getName(), stat->second, link.typeArgs);
            return false;
        }
        auto inst = cls.getInstanceFields().find(name);
        if (instanceVisible && inst != cls.getInstanceFields().end() && inst->second) {
            found = analysis::makeFieldHit(cls.getName(), inst->second, link.typeArgs);
            return false;
        }
        return true;
    });
    return found;
}

}  // namespace

ReceiverTypeResolver::ReceiverTypeResolver(
    std::shared_ptr<environment::Environment> env,
    const std::vector<std::unique_ptr<ast::ASTNode>>* documentAst,
    int cursorLine, int cursorCol,
    const analysis::CompletionScope* scope)
    : env_(std::move(env)),
      documentAst_(documentAst),
      cursorLine_(cursorLine),
      cursorCol_(cursorCol),
      scope_(scope) {}

types::UnifiedTypePtr ReceiverTypeResolver::resolve(const ast::ASTNode* receiver) const {
    if (!receiver) return nullptr;

    if (auto* n = dynamic_cast<const ast::nodes::expressions::VariableNode*>(receiver)) {
        return resolveVariable(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::MemberAccessNode*>(receiver)) {
        return resolveMemberAccess(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::MethodCallNode*>(receiver)) {
        return resolveMethodCall(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(receiver)) {
        return resolveFunctionCall(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::IndexAccessNode*>(receiver)) {
        return resolveIndexAccess(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::TernaryExpNode*>(receiver)) {
        return resolveTernary(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::NewNode*>(receiver)) {
        return resolveNew(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::SuperMemberAccessNode*>(receiver)) {
        return resolveSuperMemberAccess(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::classes::SuperMethodCallNode*>(receiver)) {
        return resolveSuperMethodCall(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::CastExpression*>(receiver)) {
        return resolveCast(*n);
    }
    if (auto* n = dynamic_cast<const ast::nodes::expressions::AwaitExpression*>(receiver)) {
        return resolvePromised(n->getExpressionPtr());
    }
    return nullptr;
}

// MYT-533 — both are member-lookup spellings, so a `T` receiver erases to its
// bound (ReceiverTypeResolver_TypeParams.cpp).
std::string ReceiverTypeResolver::resolveName(const ast::ASTNode* receiver, const std::string& member) const {
    return baseName(eraseTypeParameter(resolve(receiver), member));
}

std::string ReceiverTypeResolver::resolveTypeName(const ast::ASTNode* receiver, const std::string& member) const {
    return analysis::typeNameOf(eraseTypeParameter(resolve(receiver), member));
}

types::UnifiedTypePtr ReceiverTypeResolver::resolveVariable(
    const ast::nodes::expressions::VariableNode& node) const {
    return lookupVariableType(node.getName());
}

types::UnifiedTypePtr ReceiverTypeResolver::resolveMemberAccess(
    const ast::nodes::classes::MemberAccessNode& node) const {
    if (!env_) return nullptr;

    // For static access (`Class::field`), the LHS variable's name *is* the
    // class name. lookupVariableType handles this via the class-name
    // shortcut, so the same code path serves both static and instance.
    // MYT-496 — the full type ("Box<Int>", "Foo[]") so the receiver's own
    // generic arguments bind and arrays reach their `length`.
    const std::string ownerType = resolveTypeName(node.getObject(), node.getMemberName());
    if (ownerType.empty()) return nullptr;

    return memberFieldType(*env_, ownerType, node.getMemberName(), node.getIsStaticAccess());
}

types::UnifiedTypePtr ReceiverTypeResolver::resolveIndexAccess(
    const ast::nodes::expressions::IndexAccessNode& node) const {
    // MYT-496 — arrays only. The compiler emits ARRAY_GET for every index
    // expression (ArrayCompiler.cpp), and a "first type argument" guess would
    // type `Map<K, V>[k]` as K now that receivers keep their arguments.
    auto collType = resolve(node.getCollection());
    if (collType && collType->isArray()) {
        return collType->getElementType();
    }
    return nullptr;
}

types::UnifiedTypePtr ReceiverTypeResolver::resolveNew(
    const ast::nodes::classes::NewNode& node) const {
    return analysis::unifiedTypeFromTypeName(node.getClassName());
}

// MYT-428 — `super.f` reads the parent's instance field, its generic
// parameters bound from the `extends` clause (`super` of `IntBox extends
// Box<Int>` is `Box<Int>`).
types::UnifiedTypePtr ReceiverTypeResolver::resolveSuperMemberAccess(
    const ast::nodes::classes::SuperMemberAccessNode& node) const {
    if (!env_) return nullptr;
    const std::string parent = superTypeName();
    if (parent.empty()) return nullptr;
    return memberFieldType(*env_, parent, node.getMemberName(), /*preferStatic=*/false);
}

// MYT-428 — `((Foo) x)` is a Foo whatever `x` is (the compiler checks the
// cast, not the LSP).
types::UnifiedTypePtr ReceiverTypeResolver::resolveCast(
    const ast::nodes::expressions::CastExpression& node) const {
    return analysis::unifiedTypeOf(node.getTargetType());
}

std::string ReceiverTypeResolver::superTypeName() const {
    return analysis::typeNameOf(thisOrSuperType(enclosingClassNode(), "super"));
}

types::UnifiedTypePtr ReceiverTypeResolver::lookupVariableType(
    const std::string& name) const {
    if (name.empty()) return nullptr;

    if (name == "this" || name == "super") {
        if (auto t = thisOrSuperType(enclosingClassNode(), name)) return t;
    }

    // Class-name shortcut: `Audio` in `Audio::sndChord.play()` parses as a
    // VariableNode whose name happens to be a registered class — return the
    // class type so static-access chains type-check identically to instance.
    if (env_) {
        if (auto classReg = env_->getClassRegistry()) {
            if (auto cls = classReg->findClass(name)) {
                return types::UnifiedType::classType(cls->getName());
            }
        }
    }

    if (env_) {
        if (auto ut = qualifiedStaticFieldType(*env_, name)) return ut;
    }

    if (scope_) {
        // MYT-427 — the caret's scope: a binding (even an untyped one) shadows
        // fields and globals, exactly as the compiler resolves locals first.
        if (const auto* binding = scope_->find(name)) return binding->type;
    } else {
        // Local decl scan (most common path for `Foo f = ...` / `for (Foo f : ...)`).
        if (auto t = findLocalDeclType(name)) return t;

        // Parameter of the enclosing function/method/constructor.
        if (auto t = findParamType(name)) return t;
    }

    // MYT-497 — a bare field of the enclosing class (`engine.start()` in a method).
    if (auto hit = enclosingFieldHit(name)) {
        if (auto t = substituted(hit->field->getUnifiedType(), hit->typeArgs)) return t;
    }

    // Top-level / global variable registered in the environment (rare).
    return env_ ? globalVariableType(*env_, name) : nullptr;
}

types::UnifiedTypePtr ReceiverTypeResolver::findLocalDeclType(
    const std::string& name) const {
    if (!documentAst_) return nullptr;

    types::UnifiedTypePtr best;
    int bestLine = -1;

    // Line-based and scope-blind: the fallback when no CompletionScope is
    // known. The declaration must precede the cursor; an untyped (VOID)
    // assignment is a re-assignment, not a declaration (declaredTypeOf: null).
    auto consider = [&](const ast::ASTNode& n, const std::string& declared, types::UnifiedTypePtr ut) {
        const int line = n.getLocation().getLine();
        if (declared != name || line > cursorLine_ + 1 || line <= bestLine || !ut) return;
        best = std::move(ut);
        bestLine = line;
    };
    walkAst(*documentAst_, [&](const ast::ASTNode* n) -> bool {
        if (auto* a = dynamic_cast<const ast::nodes::statements::AssignmentNode*>(n)) {
            consider(*a, a->getVariableName(), analysis::declaredTypeOf(*a));
        } else if (auto* f = dynamic_cast<const ast::nodes::statements::ForEachNode*>(n)) {
            consider(*f, f->getVariableName(), analysis::declaredTypeOf(*f));
        }
        return false;
    });

    return best;
}

types::UnifiedTypePtr ReceiverTypeResolver::findParamType(
    const std::string& name) const {
    if (!documentAst_) return nullptr;

    auto* enclosing = findEnclosingCallable(*documentAst_, cursorLine_, cursorCol_);
    if (!enclosing) return nullptr;

    // MYT-496 — the full declared type ("Box<Apple>", "Foo[]"), not the base
    // name, so a parameter receiver substitutes like a local one.
    for (auto& [pname, type] : analysis::callableParameters(*enclosing)) {
        if (pname == name) return type;
    }
    return nullptr;
}

std::optional<analysis::FieldHit> ReceiverTypeResolver::enclosingFieldHit(
    const std::string& name) const {
    if (!env_ || name.find("::") != std::string::npos) return std::nullopt;

    // MYT-427 — the caret's scope knows its class and callable exactly; the
    // line-based finders are the fallback.
    const auto& [cls, callable] = enclosingMembers();
    if (!cls) return std::nullopt;
    const FieldContext context = fieldContextOf(*cls, callable);
    if (context == FieldContext::None) return std::nullopt;

    auto hit = visibleFieldHit(analysis::TypeHierarchy(*env_), cls->getClassName(), name,
                               context == FieldContext::Instance);
    if (!hit || !hit->field) return std::nullopt;
    // GET_FIELD checks `private` against the declaring class at runtime.
    if (hit->access == ast::AccessModifier::PRIVATE && hit->owner != cls->getClassName()) {
        return std::nullopt;
    }
    return hit;
}

const ast::nodes::classes::ClassNode* ReceiverTypeResolver::enclosingClassNode() const {
    if (scope_) return scope_->enclosingClass;
    return documentAst_ ? findEnclosingClass(*documentAst_, cursorLine_, cursorCol_) : nullptr;
}

std::string ReceiverTypeResolver::enclosingClassName() const {
    const auto* cls = enclosingMembers().cls;
    return cls ? cls->getClassName() : "";
}

const ReceiverTypeResolver::EnclosingMembers& ReceiverTypeResolver::enclosingMembers() const {
    if (enclosingMembers_) return *enclosingMembers_;
    EnclosingMembers members;
    if (scope_) {
        members.cls = scope_->enclosingClass;
        members.callable = scope_->enclosingCallable;
    } else if (documentAst_) {
        members.cls = findEnclosingClass(*documentAst_, cursorLine_, cursorCol_);
        if (members.cls && !insideClassExtent(*documentAst_, *members.cls, cursorLine_ + 1)) {
            members.cls = nullptr;
        }
        members.callable = findEnclosingCallable(*documentAst_, cursorLine_, cursorCol_);
    }
    enclosingMembers_ = members;
    return *enclosingMembers_;
}

std::vector<ReceiverTypeResolver::BareMemberSource> ReceiverTypeResolver::bareMemberSources() const {
    std::vector<BareMemberSource> sources;
    const auto& [cls, callable] = enclosingMembers();
    if (!env_ || !cls) return sources;
    const FieldContext context = fieldContextOf(*cls, callable);
    if (context == FieldContext::None) return sources;

    const std::string& self = cls->getClassName();
    if (context == FieldContext::Instance) sources.push_back({self, false});
    // The static scope covers one class only.
    analysis::TypeHierarchy(*env_).forEachClass(self, [&](const analysis::ClassLink& link) {
        sources.push_back({link.cls->getName(), true});
        return true;
    });
    return sources;
}

std::vector<analysis::MethodHit> ReceiverTypeResolver::bareMethodHits(const std::string& name) const {
    std::vector<analysis::MethodHit> visible;
    if (name.empty() || name.find("::") != std::string::npos) return visible;
    for (const auto& [type, isStatic] : bareMemberSources()) {
        const auto scope = isStatic ? analysis::MemberScope::Static : analysis::MemberScope::Instance;
        for (auto& hit : analysis::TypeHierarchy(*env_).methodsNamed(type, name, scope)) {
            if (hit.access == ast::AccessModifier::PRIVATE && hit.owner != enclosingMembers().cls->getClassName()) continue;
            visible.push_back(std::move(hit));
        }
    }
    return visible;
}

std::optional<analysis::FieldHit> ReceiverTypeResolver::bareFieldHit(const std::string& name) const {
    if (name.empty() || name == "this" || name == "super") return std::nullopt;
    if (env_) {
        if (auto classReg = env_->getClassRegistry(); classReg && classReg->findClass(name)) {
            return std::nullopt;
        }
    }
    const bool shadowed = scope_ ? scope_->find(name) != nullptr
                                 : (findLocalDeclType(name) || findParamType(name));
    if (shadowed) return std::nullopt;
    return enclosingFieldHit(name);
}

}  // namespace mtype::lsp
