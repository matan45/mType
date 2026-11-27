#include "ReceiverTypeResolver.hpp"

#include "AstPositionIndex.hpp"
#include "ImplicitObjectClass.hpp"
#include "TypeHierarchy.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../mType/ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/NewNode.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/ForEachNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/GenericType.hpp"

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/environment/registry/FieldDefinition.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceDefinition.hpp"

#include <optional>
#include <unordered_set>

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

// Coarse overload disambiguation: the first (most-derived) hit whose arity
// matches the call, else the first hit. Generic-arg inference is out of
// scope (MYT-359).
const analysis::MethodHit& pickByArity(const std::vector<analysis::MethodHit>& hits,
                                       size_t argCount) {
    for (const auto& hit : hits) {
        if (hit.params.size() == argCount) return hit;
    }
    return hits.front();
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

// `this` is the enclosing class itself; `super` keeps the `extends` clause's
// arguments (MYT-496: `Box<Int>`) so the parent's members substitute, and no
// `extends` means the implicit Object. Null when there's no enclosing class.
types::UnifiedTypePtr thisOrSuperType(const ast::nodes::classes::ClassNode* cls, const std::string& name) {
    if (!cls) return nullptr;
    if (name == "this") return types::UnifiedType::classType(cls->getClassName());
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
    int cursorLine, int cursorCol)
    : env_(std::move(env)),
      documentAst_(documentAst),
      cursorLine_(cursorLine),
      cursorCol_(cursorCol) {}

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
    return nullptr;
}

std::string ReceiverTypeResolver::resolveName(const ast::ASTNode* receiver) const {
    return baseName(resolve(receiver));
}

std::string ReceiverTypeResolver::resolveTypeName(const ast::ASTNode* receiver) const {
    return analysis::typeNameOf(resolve(receiver));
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
    const std::string ownerType = resolveTypeName(node.getObject());
    if (ownerType.empty()) return nullptr;

    return memberFieldType(*env_, ownerType, node.getMemberName(), node.getIsStaticAccess());
}

types::UnifiedTypePtr ReceiverTypeResolver::resolveMethodCall(
    const ast::nodes::classes::MethodCallNode& node) const {
    if (!env_) return nullptr;

    const std::string ownerClass = resolveTypeName(node.getObject());
    if (ownerClass.empty()) return nullptr;

    // MYT-425 — own, inherited, implicit-Object and (for interface receivers,
    // MYT-362) extended-interface methods. Fall back to the other scope to
    // mirror DocumentManager's handling of upper-case receivers whose method
    // is actually instance-side (or vice versa).
    const analysis::TypeHierarchy hierarchy(*env_);
    const auto primary = node.getIsStaticCall() ? analysis::MemberScope::Static
                                                : analysis::MemberScope::Instance;
    const auto secondary = node.getIsStaticCall() ? analysis::MemberScope::Instance
                                                  : analysis::MemberScope::Static;
    auto hits = hierarchy.methodsNamed(ownerClass, node.getMethodName(), primary);
    if (hits.empty()) hits = hierarchy.methodsNamed(ownerClass, node.getMethodName(), secondary);
    if (hits.empty()) return nullptr;

    const auto& chosen = pickByArity(hits, node.getArguments().size());
    return substituted(chosen.declaredReturn, chosen.typeArgs);
}

types::UnifiedTypePtr ReceiverTypeResolver::resolveFunctionCall(
    const ast::nodes::functions::FunctionCallNode& node) const {
    if (!env_) return nullptr;
    auto func = env_->findFunction(node.getFunctionName());
    if (!func) return nullptr;
    return func->getUnifiedReturnType();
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

types::UnifiedTypePtr ReceiverTypeResolver::resolveTernary(
    const ast::nodes::expressions::TernaryExpNode& node) const {
    if (auto t = resolve(node.getTrueExpression())) return t;
    return resolve(node.getFalseExpression());
}

types::UnifiedTypePtr ReceiverTypeResolver::resolveNew(
    const ast::nodes::classes::NewNode& node) const {
    return analysis::unifiedTypeFromTypeName(node.getClassName());
}

types::UnifiedTypePtr ReceiverTypeResolver::lookupVariableType(
    const std::string& name) const {
    if (name.empty()) return nullptr;

    if ((name == "this" || name == "super") && documentAst_) {
        if (auto t = thisOrSuperType(findEnclosingClass(*documentAst_, cursorLine_, cursorCol_), name)) {
            return t;
        }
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

    // Local decl scan (most common path for `Foo f = ...` / `for (Foo f : ...)`).
    if (auto t = findLocalDeclType(name)) return t;

    // Parameter of the enclosing function/method/constructor.
    if (auto t = findParamType(name)) return t;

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

    walkAst(*documentAst_, [&](const ast::ASTNode* n) -> bool {
        if (auto* a = dynamic_cast<const ast::nodes::statements::AssignmentNode*>(n)) {
            if (a->getVariableName() != name) return false;
            if (a->getVariableType() == value::ValueType::VOID) return false;  // re-assignment, not a decl
            int line = a->getLocation().getLine();
            if (line > cursorLine_ + 1) return false;  // decl must precede the cursor
            if (line <= bestLine) return false;
            std::string cls = a->getClassName();
            types::UnifiedTypePtr ut = cls.empty()
                ? types::UnifiedType::primitive(a->getVariableType())
                : analysis::unifiedTypeFromTypeName(cls);
            if (ut) {
                best = ut;
                bestLine = line;
            }
        } else if (auto* f = dynamic_cast<const ast::nodes::statements::ForEachNode*>(n)) {
            if (f->getVariableName() != name) return false;
            int line = f->getLocation().getLine();
            if (line > cursorLine_ + 1) return false;
            if (line <= bestLine) return false;
            const auto& tinfo = f->getVariableTypeInfo();
            types::UnifiedTypePtr ut = tinfo.className.empty()
                ? types::UnifiedType::primitive(tinfo.baseType)
                : analysis::unifiedTypeFromTypeName(tinfo.className);
            if (ut) {
                best = ut;
                bestLine = line;
            }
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
    auto fromGenericList = [&](const auto& params) -> types::UnifiedTypePtr {
        for (const auto& [pname, gt] : params) {
            if (pname == name) return analysis::unifiedTypeOf(gt.get());
        }
        return nullptr;
    };

    if (auto* f = dynamic_cast<const ast::nodes::functions::FunctionNode*>(enclosing)) {
        return fromGenericList(f->getGenericParameters());
    }
    if (auto* m = dynamic_cast<const ast::nodes::classes::MethodNode*>(enclosing)) {
        return fromGenericList(m->getGenericParameters());
    }
    // Constructor parameters are ParameterTypes that already carry the full
    // spelling (ParameterParser: forClass("Box<Int>") / forArray("Foo[]")).
    if (auto* c = dynamic_cast<const ast::nodes::classes::ConstructorNode*>(enclosing)) {
        for (const auto& [pname, pt] : c->getParametersWithTypes()) {
            if (pname == name) return analysis::unifiedTypeFromTypeName(pt.toString());
        }
    }
    return nullptr;
}

std::optional<analysis::FieldHit> ReceiverTypeResolver::enclosingFieldHit(
    const std::string& name) const {
    if (!documentAst_ || !env_ || name.find("::") != std::string::npos) return std::nullopt;

    const auto* cls = findEnclosingClass(*documentAst_, cursorLine_, cursorCol_);
    if (!cls || !insideClassExtent(*documentAst_, *cls, cursorLine_ + 1)) return std::nullopt;
    const FieldContext context =
        fieldContextOf(*cls, findEnclosingCallable(*documentAst_, cursorLine_, cursorCol_));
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

std::optional<analysis::FieldHit> ReceiverTypeResolver::bareFieldHit(const std::string& name) const {
    if (name.empty() || name == "this" || name == "super") return std::nullopt;
    if (env_) {
        if (auto classReg = env_->getClassRegistry(); classReg && classReg->findClass(name)) {
            return std::nullopt;
        }
    }
    if (findLocalDeclType(name) || findParamType(name)) return std::nullopt;
    return enclosingFieldHit(name);
}

}  // namespace mtype::lsp
