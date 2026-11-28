// MYT-533 — receivers typed by a type parameter (`T item; item.|`). The LSP
// registers `T` as a plain class name (TypeNames), which TypeHierarchy doesn't
// know, so member lookups erase it to what the compiler lets the call reach:
// the parameter's first `extends` bound, else Object. The compiler skips the
// method-existence check for such receivers and dispatches by name at runtime
// (CompileTimeValidator::validateInstanceMethodExists); probed under JIT and
// --no-jit on 2026-11-28 — a bounded call, Object's methods on an unbounded
// `T`, and method- and function-level bounds all run.

#include "ReceiverTypeResolver.hpp"

#include "DeclaredTypes.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"

#include <string>
#include <unordered_set>

namespace mtype::lsp {

namespace {

// A method's own type parameters are in scope only inside that method; the
// line-based callable finder can hand back the last method of a class the
// cursor has already left (script code below it).
bool isMethodOf(const ast::nodes::classes::ClassNode* cls, const ast::ASTNode* callable) {
    if (!cls) return false;
    for (const auto& method : cls->getMethods()) {
        if (method.get() == callable) return true;
    }
    return false;
}

}  // namespace

types::UnifiedTypePtr ReceiverTypeResolver::eraseTypeParameter(types::UnifiedTypePtr type) const {
    if (!type || !type->isClass() || type->isParameterized()) return type;

    const auto& members = enclosingMembers();
    const ast::ASTNode* callable = members.callable;
    if (dynamic_cast<const ast::nodes::classes::MethodNode*>(callable) && !isMethodOf(members.cls, callable)) {
        callable = nullptr;
    }
    if (!callable && !members.cls) return type;

    // `T extends U`, `U extends Fruit` -> Fruit; the seen-set ends a cycle
    // (`T extends T` parses) on the last name reached.
    types::UnifiedTypePtr current = type;
    std::unordered_set<std::string> seen;
    while (current->isClass() && !current->isParameterized() && seen.insert(current->getName()).second) {
        const auto bound = analysis::typeParameterBound(current->getName(), callable, members.cls);
        if (!bound) break;
        auto erased = analysis::unifiedTypeFromTypeName(*bound);
        if (!erased) break;
        current = std::move(erased);
    }
    if (current == type) return type;
    return type->isNullable() && !current->isNullable() ? current->makeNullable() : current;
}

}  // namespace mtype::lsp
