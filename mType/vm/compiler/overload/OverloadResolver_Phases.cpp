#include "OverloadResolver.hpp"
#include <cstddef>
#include "../../../environment/Environment.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include <algorithm>
#include <climits>

namespace vm::compiler::overload
{
    template<typename T>
    CandidateMatch OverloadResolver::matchCandidate(
        const std::shared_ptr<T>& candidate,
        const std::vector<value::ParameterType>& argumentTypes,
        const std::vector<std::string>& typeArguments,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        CandidateMatch match;
        const auto& parameters = getParameters(candidate);

        if (parameters.size() != argumentTypes.size()) {
            match.totalScore = INT_MAX;
            return match;
        }

        // MYT-608: the candidate's own type parameters plus the scope's.
        TypeParameterNames declared = typeParameters ? *typeParameters : TypeParameterNames{};
        const auto& own = candidate->getGenericTypeParameters();
        TypeBindings bindings;
        for (size_t i = 0; i < own.size(); ++i) {
            if (own.size() == typeArguments.size()) {
                bindings.emplace(own[i].name, typeArguments[i]);
            } else {
                declared.insert(own[i].name);
            }
        }

        match.conversions.reserve(argumentTypes.size());
        for (size_t i = 0; i < argumentTypes.size(); ++i) {
            auto conversion = analyzeParameterConversion(
                argumentTypes[i], boundParameter(parameters[i].second, bindings), environment, &declared);
            match.conversions.push_back(conversion);
        }

        match.calculateScore();
        return match;
    }

    template<typename T>
    std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>> OverloadResolver::filterViableCandidates(
        const std::vector<std::shared_ptr<T>>& candidates,
        const std::vector<value::ParameterType>& argumentTypes,
        const std::vector<std::string>& typeArguments,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>> viableMatches;

        for (const auto& candidate : candidates) {
            CandidateMatch match = matchCandidate(candidate, argumentTypes, typeArguments, environment, typeParameters);
            // Viable = valid conversions AND parameter count matched (totalScore != INT_MAX).
            if (match.isViable() && match.totalScore != INT_MAX) {
                viableMatches.emplace_back(candidate, match);
            }
        }

        return viableMatches;
    }

    template<typename T>
    OverloadResolutionResult<T> OverloadResolver::selectBestCandidate(
        const std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>>& viableMatches)
    {
        OverloadResolutionResult<T> result;

        if (viableMatches.empty()) {
            result.hasViableCandidates = false;
            return result;
        }

        result.hasViableCandidates = true;

        std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>> bestMatches;
        bestMatches.push_back(viableMatches[0]);

        for (size_t i = 1; i < viableMatches.size(); ++i) {
            const auto& current = viableMatches[i];
            const auto& best = bestMatches[0];

            if (current.second.isBetterThan(best.second)) {
                bestMatches.clear();
                bestMatches.push_back(current);
            } else if (!best.second.isBetterThan(current.second)) {
                // Neither candidate dominates the other (e.g. one wins on
                // param[0], the other on param[1] — compute(int,float) vs
                // compute(float,int) called with (int,int)). That's ambiguity,
                // not "pick the first one". The earlier isEquivalentTo gate
                // missed the mixed-conversion case because it only compared
                // matching ConversionType+distance per slot.
                bestMatches.push_back(current);
            }
        }

        if (bestMatches.size() > 1) {
            result.isAmbiguous = true;
            for (const auto& match : bestMatches) {
                result.ambiguousCandidates.push_back(match.first);
            }
        } else {
            result.isAmbiguous = false;
            result.selectedOverload = bestMatches[0].first;
        }

        for (const auto& match : viableMatches) {
            bool isBest = false;
            for (const auto& best : bestMatches) {
                if (match.first == best.first) {
                    isBest = true;
                    break;
                }
            }
            if (!isBest) {
                result.viableCandidates.push_back(match.first);
            }
        }

        return result;
    }

    template<typename T>
    bool OverloadResolver::isGeneric(const std::shared_ptr<T>& candidate, const environment::Environment& environment,
                                     const TypeParameterNames* typeParameters)
    {
        if (!candidate->getGenericTypeParameters().empty()) {
            return true;
        }
        const auto& parameters = getParameters(candidate);
        return std::any_of(parameters.begin(), parameters.end(), [&](const auto& parameter) {
            const auto names = ::types::TypeConversionUtils::typeIdentifiers(parameter.second.toString());
            return std::any_of(names.begin(), names.end(), [&](const std::string& name) {
                return isTypeParameter(name, environment, typeParameters);
            });
        });
    }

    template<typename T>
    OverloadResolutionResult<T> OverloadResolver::resolveCall(
        const std::vector<std::shared_ptr<T>>& candidates,
        const std::vector<value::ParameterType>& argumentTypes,
        const std::vector<std::string>& typeArguments,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        const auto best = [&](const std::vector<std::shared_ptr<T>>& overloads) {
            return selectBestCandidate(filterViableCandidates(overloads, argumentTypes, typeArguments, environment,
                                                              typeParameters));
        };
        if (!typeArguments.empty()) {
            return best(withTypeParameterCount(candidates, typeArguments.size()));
        }
        std::vector<std::shared_ptr<T>> plain;
        std::vector<std::shared_ptr<T>> generic;
        for (const auto& candidate : candidates) {
            (isGeneric(candidate, environment, typeParameters) ? generic : plain).push_back(candidate);
        }
        const auto result = best(plain);
        return result.hasViableCandidates ? result : best(generic);
    }

    OverloadResolutionResult<runtimeTypes::klass::MethodDefinition> OverloadResolver::resolveMethodOverload(
        const std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>& candidates,
        const std::vector<value::ParameterType>& argumentTypes,
        const std::vector<std::string>& typeArguments,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        return resolveCall(candidates, argumentTypes, typeArguments, environment, typeParameters);
    }

    OverloadResolutionResult<runtimeTypes::global::FunctionDefinition> OverloadResolver::resolveFunctionOverload(
        const std::vector<std::shared_ptr<runtimeTypes::global::FunctionDefinition>>& candidates,
        const std::vector<value::ParameterType>& argumentTypes,
        const std::vector<std::string>& typeArguments,
        const environment::Environment& environment,
        const TypeParameterNames* typeParameters)
    {
        return resolveCall(candidates, argumentTypes, typeArguments, environment, typeParameters);
    }

} // namespace vm::compiler::overload
