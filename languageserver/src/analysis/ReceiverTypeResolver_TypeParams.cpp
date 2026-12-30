// MYT-533 — receivers typed by a type parameter (`T item; item.|`). The LSP
// registers `T` as a plain class name (TypeNames), which TypeHierarchy doesn't
// know, so member lookups erase it to what the compiler lets the call reach:
// the parameter's `extends` bounds (MYT-740: each of them), else Object.

#include "ReceiverTypeResolver.hpp"

#include "DeclaredTypes.hpp"
#include "ImplicitObjectClass.hpp"
#include "TypeHierarchy.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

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

// The types `type` is bounded by, a bound that is itself a type parameter
// replaced by its own: `T extends U`, `U extends Fruit` -> Fruit. In the
// compiler's order (GenericScopeHelper::typeParamBoundsInScope), without
// repeats, which also ends a cycle.
std::vector<types::UnifiedTypePtr> leafBounds(const types::UnifiedTypePtr& type, const ast::ASTNode* callable,
                                              const ast::nodes::classes::ClassNode* cls) {
    std::vector<types::UnifiedTypePtr> leaves;
    std::vector<types::UnifiedTypePtr> pending{type};
    std::unordered_set<std::string> seen;
    for (std::size_t next = 0; next < pending.size(); ++next) {
        const auto current = pending[next];
        if (!current || !seen.insert(analysis::typeNameOf(current)).second) continue;
        const auto bounds = current->isClass() && !current->isParameterized()
            ? analysis::typeParameterBounds(current->getName(), callable, cls)
            : std::nullopt;
        if (!bounds) leaves.push_back(current);
        for (const auto& bound : bounds.value_or(std::vector<std::string>{})) {
            pending.push_back(analysis::unifiedTypeFromTypeName(bound));
        }
    }
    if (leaves.empty()) leaves.push_back(analysis::unifiedTypeFromTypeName(analysis::kObjectClassName));
    return leaves;
}

}  // namespace

const ast::ASTNode* ReceiverTypeResolver::enclosingCallable() const {
    const auto& members = enclosingMembers();
    const bool isLeft = dynamic_cast<const ast::nodes::classes::MethodNode*>(members.callable) &&
        !isMethodOf(members.cls, members.callable);
    return isLeft ? nullptr : members.callable;
}

std::vector<types::UnifiedTypePtr> ReceiverTypeResolver::memberTypes(const types::UnifiedTypePtr& type) const {
    if (!type) return {};
    auto leaves = leafBounds(type, enclosingCallable(), enclosingMembers().cls);
    for (auto& leaf : leaves) {
        if (type->isNullable() && !leaf->isNullable()) leaf = leaf->makeNullable();
    }
    return leaves;
}

types::UnifiedTypePtr ReceiverTypeResolver::eraseTypeParameter(const types::UnifiedTypePtr& type,
                                                               const std::string& member) const {
    const auto candidates = memberTypes(type);
    if (candidates.empty()) return type;
    if (candidates.size() > 1 && !member.empty() && env_) {
        const analysis::TypeHierarchy hierarchy(*env_);
        for (const auto& candidate : candidates) {
            if (!hierarchy.declaringTypeOf(analysis::typeNameOf(candidate), member).empty()) return candidate;
        }
    }
    return candidates.front();
}

std::vector<std::string> ReceiverTypeResolver::memberTypeNames(const types::UnifiedTypePtr& type) const {
    std::vector<std::string> names;
    for (const auto& candidate : memberTypes(type)) names.push_back(analysis::typeNameOf(candidate));
    return names;
}

}  // namespace mtype::lsp
