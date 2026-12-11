#pragma once

#include "MemberHits.hpp"
#include "TypeGraphFacts.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace mtype::lsp::analysis
{
    // MYT-433 — matching a method against the members of the types below it
    // in the workspace type graph, for Go to Implementation. The graph-data
    // counterpart of overloadMatchesSignature (InterfaceConformance.hpp),
    // which needs one document's registry objects and so can't see closed
    // files.

    // The method implementations are looked for: its name, its parameter
    // count (unknown when the caller couldn't count it), and its declared
    // parameter types, needed only to tell apart overloads of one arity.
    struct MethodShape
    {
        std::string name;
        std::optional<std::size_t> arity;
        std::optional<std::vector<std::string>> paramTypes;  // spaces removed, base's own generic names
        std::vector<std::string> typeParams;                 // the base method's own `<R>`, matched by position
    };

    // `T` -> `T` for each of `params`: a type's view of its own parameters.
    TypeArgMap identityBindings(const std::vector<std::string>& params);

    // What a child's `extends` / `implements` clause binds the parent's
    // generic parameters to: `class IntBox extends Box<Int>` binds Box's `T`
    // to "Int". Positional; a raw or malformed clause binds nothing.
    TypeArgMap edgeBindings(const std::vector<std::string>& parentParams, const SupertypeEdge& edge);

    // Carries bindings one level down: `toParent` maps the base's parameters
    // to the parent's spellings; the result maps them to the child's.
    TypeArgMap composeBindings(const TypeArgMap& toParent, const TypeArgMap& parentToChild);

    // Whether `member` implements or overrides `base` in a type whose view of
    // the base's parameters is `baseToChild`: a concrete instance method of
    // the same name and arity (synthetic members count), whose parameter
    // types equal the base's substituted ones when the base names them. A
    // generic method's own type parameters correspond by position, so
    // `<R> map(Function<T, R>)` matches `<U> map(Function<T, U>)`.
    bool implementsMethod(const TypeMember& member, const MethodShape& base, const TypeArgMap& baseToChild);

    // A type spelling compared the way the graph stores parameter types.
    std::string withoutSpaces(const std::string& spelling);
}
