#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "SupertypeProjector.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace ast
{
    struct GenericTypeParameter;
}

namespace vm::compiler::types
{
    // What is wrong with the type arguments of a written type, as reported.
    struct TypeArgumentViolation
    {
        std::string message;
    };

    /**
     * MYT-731: whether the type arguments of a written type are as many as its
     * type parameters and satisfy their bounds
     * (`class Sink<T extends Named>`, `Sink<Pear>`).
     *
     * An argument satisfies a bound when it is the bound or a subtype of it
     * with the same type arguments; the bound is read with every parameter
     * substituted (`T extends Comparable<T>`). A type parameter in scope counts
     * through its own bounds. `?` is ignored. A name the environment does not
     * know satisfies everything: another check reports it.
     */
    class GenericBoundChecker
    {
    public:
        // The type parameters in scope and their bounds.
        using Scope = std::unordered_map<std::string, std::vector<std::string>>;

        explicit GenericBoundChecker(const environment::Environment& environment);

        // The first violation in `type`, its nested type arguments included.
        [[nodiscard]] std::optional<TypeArgumentViolation> check(const std::string& type, const Scope& scope) const;

        // The same for a type in an `extends` or `implements` clause, which has
        // to give type arguments to a generic type: without them every
        // inherited member keeps a type parameter that nothing binds.
        [[nodiscard]] std::optional<TypeArgumentViolation> checkParent(const std::string& type,
                                                                       const Scope& scope) const;

        // The first name in `type` that is no class, interface, built-in type
        // or type parameter in `scope`.
        [[nodiscard]] std::optional<std::string> unknownName(const std::string& type, const Scope& scope) const;

    private:
        enum class Reach { No, Yes, Unknown };

        const environment::Environment& environment;
        SupertypeProjector projector;
        ::types::TypeSubstitutionService substitution;

        [[nodiscard]] const std::vector<ast::GenericTypeParameter>* parametersOf(const std::string& baseName) const;

        [[nodiscard]] std::optional<TypeArgumentViolation> checkArguments(
            const std::string& type, const std::vector<std::string>& arguments, const Scope& scope) const;

        // "Class 'Box' expects 1 type argument(s) but 2 provided".
        [[nodiscard]] TypeArgumentViolation wrongCount(const std::string& baseName, size_t expected,
                                                       size_t provided) const;

        [[nodiscard]] bool satisfies(const std::string& argument, const std::string& bound, const Scope& scope,
                                     std::unordered_set<std::string>& visited) const;

        // Whether `baseName` has `targetBase` among its supertypes, by name.
        [[nodiscard]] Reach reaches(const std::string& baseName, const std::string& targetBase,
                                    std::unordered_set<std::string>& visited) const;
    };
}
