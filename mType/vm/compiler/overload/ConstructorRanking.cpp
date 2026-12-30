#include "ConstructorRanking.hpp"
#include <algorithm>
#include <utility>

namespace vm::compiler::overload
{
    ConstructorRanking::ConstructorRanking(const environment::Environment& environment, const Bindings& bindings,
                                           const TypeParameterNames& typeParameters,
                                           OverloadResolver::MayBeNull mayBeNull)
        : environment(environment)
        , bindings(bindings)
        , typeParameters(typeParameters)
        , mayBeNull(std::move(mayBeNull))
    {
    }

    std::vector<const ConstructorRanking::Constructor*> ConstructorRanking::withParameterCount(
        const runtimeTypes::klass::ClassDefinition& classDef, size_t count)
    {
        std::vector<const Constructor*> constructors;
        for (const auto& constructor : classDef.getConstructors())
        {
            if (constructor->getParameterCount() == count)
            {
                constructors.push_back(constructor.get());
            }
        }
        return constructors;
    }

    std::vector<ConstructorRanking::Ranked> ConstructorRanking::bestOf(
        const std::vector<const Constructor*>& constructors,
        const std::vector<value::ParameterType>& argumentTypes) const
    {
        std::vector<Ranked> ranked;
        for (const auto* constructor : constructors)
        {
            auto candidate = rank(*constructor, argumentTypes);
            if (candidate.takesLambdas)
            {
                ranked.push_back(std::move(candidate));
            }
        }
        return unbeaten(std::move(ranked));
    }

    std::vector<ConstructorRanking::Ranked> ConstructorRanking::unbeaten(std::vector<Ranked> ranked)
    {
        const auto isByTarget = [](const Ranked& one) { return one.byTarget; };
        const auto any = [&ranked](bool byTarget) {
            return std::any_of(ranked.begin(), ranked.end(), [byTarget](const Ranked& one) {
                return one.complete && one.byTarget == byTarget;
            });
        };
        if (any(true) && !any(false))
        {
            std::erase_if(ranked, [](const Ranked& one) { return !one.complete; });
        }
        else if (!std::all_of(ranked.begin(), ranked.end(), isByTarget))
        {
            std::erase_if(ranked, isByTarget);
        }
        return CandidateMatch::unbeaten(ranked, [](const Ranked& one) -> const CandidateMatch& { return one.match; });
    }

    bool ConstructorRanking::anyTakes(const std::vector<const Constructor*>& constructors,
                                      const std::vector<value::ParameterType>& argumentTypes) const
    {
        return std::any_of(constructors.begin(), constructors.end(), [&](const Constructor* constructor) {
            return rank(*constructor, argumentTypes).complete;
        });
    }

    ConstructorRanking::Ranked ConstructorRanking::rank(const Constructor& constructor,
                                                        const std::vector<value::ParameterType>& argumentTypes) const
    {
        Ranked ranked{&constructor, {}, true, true};
        for (size_t i = 0; i < argumentTypes.size(); ++i)
        {
            const auto parameter =
                OverloadResolver::boundParameter(constructor.getParametersWithTypes()[i].second, bindings, mayBeNull);
            auto conversion = OverloadResolver::analyzeParameterConversion(argumentTypes[i].withoutTarget(), parameter,
                                                                           environment, &typeParameters);
            if (!conversion.isValid())
            {
                conversion = OverloadResolver::analyzeParameterConversion(argumentTypes[i], parameter, environment,
                                                                          &typeParameters);
                ranked.byTarget = ranked.byTarget || conversion.isValid();
            }
            if (!conversion.isValid())
            {
                // ParameterValidator accepted it, so it only ranks last; but
                // that accepts a lambda for any type (MYT-744).
                conversion = ParameterConversion(ConversionType::GENERIC_PARAMETER, 0);
                ranked.complete = false;
                ranked.takesLambdas = ranked.takesLambdas && !argumentTypes[i].lambdaParameterCount;
            }
            ranked.match.conversions.push_back(conversion);
        }
        ranked.match.calculateScore();
        return ranked;
    }
}
