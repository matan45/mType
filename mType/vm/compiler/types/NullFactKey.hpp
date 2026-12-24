#pragma once
#include <optional>
#include <string>
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace ast { class ASTNode; }

namespace vm::compiler::types
{
    /**
     * MYT-608: the name a null fact is kept under (NullNarrowingTracker):
     * `x` for a variable; `this.f`, `super.f`, `x.f`, `x.f.g` for a field path
     * rooted at a variable, `this` or `super`. A call, an index, a safe
     * navigation (`?.`) or a static field has no key: its value is not a
     * stable path between the check and the use. The tracker's key resolver
     * spells a bare field name (`f`) from `this`, so a check on `f` and a read
     * of `this.f` meet.
     */
    class NullFactKey
    {
    public:
        static std::optional<std::string> of(ast::ASTNode* node);
        // The key of `object.member`, e.g. a member assignment's target.
        static std::optional<std::string> ofMember(ast::ASTNode* object, const std::string& member, bool safe);
        // The key of `super.member`.
        static std::string ofSuperField(const std::string& member);
    };
}
