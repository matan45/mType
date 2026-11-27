#include "ReceiverTypeResolver.hpp"

#include "AstPositionIndex.hpp"
#include "ImplicitObjectClass.hpp"
#include "TypeHierarchy.hpp"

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
#include "../../../mType/ast/GenericType.hpp"

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/environment/registry/FieldDefinition.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceDefinition.hpp"

#include <unordered_set>

namespace mtype::lsp {

types::UnifiedTypePtr unifiedTypeFromClassName(const std::string& className) {
    if (className.empty()) return nullptr;

    // Strip trailing `[]` pairs and wrap in arrayOf for each one. So "Foo[][]"
    // becomes arrayOf(arrayOf(classType("Foo"))). The mType parser stores
    // array decls as `className = "Foo[]"` on AssignmentNode (see
    // StatementParser::parseDeclaration), so this is the place to recover
    // array-ness for receiver chains like `arr[0].method()`.
    std::string base = className;
    int arrayDepth = 0;
    while (base.size() >= 2 && base.compare(base.size() - 2, 2, "[]") == 0) {
        base.resize(base.size() - 2);
        ++arrayDepth;
    }

    // Strip any trailing `<...>` generic-argument suffix — the LSP only keys
    // by base class name (mirrors DocumentManager's existing `lt = varType
    // .find('<')` trim in findDefinition / getTypeInfo).
    if (auto lt = base.find('<'); lt != std::string::npos) {
        base = base.substr(0, lt);
    }

    if (base.empty()) return nullptr;

    types::UnifiedTypePtr ut = types::UnifiedType::classType(base);
    for (int i = 0; i < arrayDepth; ++i) {
        ut = types::UnifiedType::arrayOf(ut);
    }
    return ut;
}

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

// MYT-425 — apply the declaring type's generic bindings (e.g. Box's
// {T: "Int"} when reached through `IntBox extends Box<Int>`). LSP-built
// types are `classType("T")`, not GenericParameter nodes, so
// UnifiedType::substitute would be a no-op; substitute the display string
// instead and rebuild.
types::UnifiedTypePtr substituted(const types::UnifiedTypePtr& type,
                                  const analysis::TypeArgMap& typeArgs) {
    if (!type || typeArgs.empty()) return type;
    const std::string original = type->toString();
    const std::string resolved = analysis::substituteTypeName(original, typeArgs);
    if (resolved == original) return type;
    return unifiedTypeFromClassName(resolved);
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
    auto ownerType = resolve(node.getObject());
    std::string ownerClass = baseName(ownerType);
    if (ownerClass.empty()) return nullptr;

    return memberFieldType(*env_, ownerClass, node.getMemberName(), node.getIsStaticAccess());
}

types::UnifiedTypePtr ReceiverTypeResolver::resolveMethodCall(
    const ast::nodes::classes::MethodCallNode& node) const {
    if (!env_) return nullptr;

    auto ownerType = resolve(node.getObject());
    std::string ownerClass = baseName(ownerType);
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
    auto collType = resolve(node.getCollection());
    if (!collType) return nullptr;
    if (collType->isArray()) {
        return collType->getElementType();
    }
    // Parameterized collection types (List<Foo>, ArrayList<Foo>) — first type
    // argument is the element. We don't try to validate that the receiver
    // actually implements an indexable interface; LSP best-effort.
    const auto& args = collType->getTypeArguments();
    if (!args.empty()) {
        return args.front();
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
    return unifiedTypeFromClassName(node.getClassName());
}

types::UnifiedTypePtr ReceiverTypeResolver::lookupVariableType(
    const std::string& name) const {
    if (name.empty()) return nullptr;

    if ((name == "this" || name == "super") && documentAst_) {
        if (auto* cls = findEnclosingClass(*documentAst_, cursorLine_, cursorCol_)) {
            if (name == "this") {
                return types::UnifiedType::classType(cls->getClassName());
            }
            // MYT-425 — strip generic args (`extends Box<Int>` → Box) so the
            // registry lookup hits; no `extends` means the implicit Object.
            if (cls->hasParentClass()) {
                return unifiedTypeFromClassName(cls->getParentClassName());
            }
            return types::UnifiedType::classType(analysis::kObjectClassName);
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

    // MYT-359 — qualified `Class::staticField` form. `parseScopeResolution`
    // (ExpressionParser.cpp:637) collapses `Audio::sndChord` to a single
    // `VariableNode("Audio::sndChord")` whenever it isn't followed by `(`,
    // so chains like `Audio::sndChord.play()` and `App::outer.inner.play()`
    // both surface here with a `::` in the name. Split at the last `::`,
    // resolve the LHS as a class, and look up the RHS as a static field
    // (falling back to instance fields for parity with MYT-358).
    if (auto sep = name.rfind("::"); sep != std::string::npos && env_) {
        const std::string ownerName = name.substr(0, sep);
        const std::string memberName = name.substr(sep + 2);
        if (auto ut = memberFieldType(*env_, ownerName, memberName, /*preferStatic=*/true)) {
            return ut;
        }
    }

    // Local decl scan (most common path for `Foo f = ...` / `for (Foo f : ...)`).
    if (auto t = findLocalDeclType(name)) return t;

    // Parameter of the enclosing function/method/constructor.
    if (auto t = findParamType(name)) return t;

    // Top-level / global variable registered in the environment (rare).
    if (env_) {
        if (auto v = env_->findVariable(name)) {
            if (auto ut = v->getUnifiedType()) return ut;
            if (!v->getClassName().empty()) {
                return unifiedTypeFromClassName(v->getClassName());
            }
        }
    }
    return nullptr;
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
                : unifiedTypeFromClassName(cls);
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
                : unifiedTypeFromClassName(tinfo.className);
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

    auto fromGenericList = [&](const auto& params) -> types::UnifiedTypePtr {
        for (const auto& [pname, gt] : params) {
            if (pname != name) continue;
            if (!gt) return nullptr;
            std::string base = gt->getBaseTypeName();
            if (base.empty()) return nullptr;
            return types::UnifiedType::classType(base);
        }
        return nullptr;
    };

    if (auto* f = dynamic_cast<const ast::nodes::functions::FunctionNode*>(enclosing)) {
        return fromGenericList(f->getGenericParameters());
    }
    if (auto* m = dynamic_cast<const ast::nodes::classes::MethodNode*>(enclosing)) {
        return fromGenericList(m->getGenericParameters());
    }
    // ConstructorNode params live in a different shape; skip — receiver
    // chains keyed on a constructor parameter are vanishingly rare in mType
    // code, and the LSP gracefully falls back to nullptr here.
    return nullptr;
}

}  // namespace mtype::lsp
