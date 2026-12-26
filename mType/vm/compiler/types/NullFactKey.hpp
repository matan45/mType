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
     * rooted at a variable, `this` or `super`; `S::f` for a static field. A
     * call, an index or a safe navigation (`?.`) has no key: its value is not a
     * stable path between the check and the use. The tracker's key resolver
     * spells a bare field name (`f`) from `this` or from the class that
     * declares the static field, so a check on `f` and a read of `this.f` meet.
     */
    class NullFactKey
    {
    public:
        static std::optional<std::string> of(ast::ASTNode* node);
        // MYT-749: the same with `?.` read as `.`: when `a?.b` is not null,
        // or is stored to, it is `a.b`.
        static std::optional<std::string> throughSafe(ast::ASTNode* node);
        // The key of `super.member`.
        static std::string ofSuperField(const std::string& member);

        // MYT-749: the key an assignment to an existing variable or a field
        // stores to; a typed declaration is a new variable. None when the value
        // assigns what the path starts from.
        static std::optional<std::string> ofAssigned(ast::ASTNode* assignment);
        // The key that holds the value of `node`: `x` also for `(x = f())`.
        static std::optional<std::string> ofValue(ast::ASTNode* node);

        // The variable a key starts at: `x` for `x#4.f`.
        static std::string rootName(const std::string& key);
        // Whether an assignment to `assigned` can change what `key` holds;
        // `f` may be `this.f` or `S::f`.
        static bool mayBeBelow(const std::string& key, const std::string& assigned);
    };
}
