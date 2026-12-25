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
        std::vector<Ranked> best;
        for (const auto* constructor : constructors)
        {
            auto ranked = rank(*constructor, argumentTypes);
            if (!ranked.takesLambdas)
            {
                continue;
            }
            if (best.empty() || ranked.match.isBetterThan(best.front().match))
            {
                best.assign(1, std::move(ranked));
            }
            else if (!best.front().match.isBetterThan(ranked.match))
            {
                best.push_back(std::move(ranked));
            }
        }
        return best;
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
            auto conversion =
                OverloadResolver::analyzeParameterConversion(argumentTypes[i], parameter, environment, &typeParameters);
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
