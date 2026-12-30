#pragma once
#include <cstddef>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "OverloadResolver.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::compiler::overload
{
    /**
     * MYT-721: how well the constructors of a class fit the types of the
     * arguments, by conversion like method overloads (OverloadResolver).
     * ConstructorSelector decides by it which one a call runs; so does the
     * language server where it knows the types.
     */
    class ConstructorRanking
    {
    public:
        using Constructor = runtimeTypes::klass::ConstructorDefinition;
        using Bindings = std::unordered_map<std::string, std::string>;
        using TypeParameterNames = std::unordered_set<std::string>;

        struct Ranked
        {
            const Constructor* constructor;
            CandidateMatch match;
            bool complete;  // every argument's conversion is known
            bool takesLambdas;
            // Whether it takes a call among the arguments only as what that is
            // for the parameter (ParameterType::typeForTarget).
            bool byTarget = false;
        };

        // Borrows the first three. `bindings` are the class's type arguments
        // ({T: Int}); `typeParameters` the names that may stay unbound in a
        // parameter type; `mayBeNull` whether one of the caller's may stand for null.
        ConstructorRanking(const environment::Environment& environment, const Bindings& bindings,
                           const TypeParameterNames& typeParameters, OverloadResolver::MayBeNull mayBeNull = {});

        static std::vector<const Constructor*> withParameterCount(const runtimeTypes::klass::ClassDefinition& classDef,
                                                                  size_t count);

        // The best of `constructors`, which take as many parameters as there
        // are arguments; several when they tie, none when a lambda fits none.
        std::vector<Ranked> bestOf(const std::vector<const Constructor*>& constructors,
                                   const std::vector<value::ParameterType>& argumentTypes) const;

        // Those of `ranked` that no other one beats. One that takes the types
        // which the arguments have by themselves comes first, then one that
        // takes all of them as what they are for its parameters.
        static std::vector<Ranked> unbeaten(std::vector<Ranked> ranked);

        // Whether one of them is known to take arguments of these types.
        bool anyTakes(const std::vector<const Constructor*>& constructors,
                      const std::vector<value::ParameterType>& argumentTypes) const;

    private:
        const environment::Environment& environment;
        const Bindings& bindings;
        const TypeParameterNames& typeParameters;
        const OverloadResolver::MayBeNull mayBeNull;

        Ranked rank(const Constructor& constructor, const std::vector<value::ParameterType>& argumentTypes) const;
    };
}
