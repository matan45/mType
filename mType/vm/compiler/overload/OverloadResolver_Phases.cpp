#include "OverloadResolver.hpp"
#include <cstddef>
#include "../../../environment/Environment.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include <algorithm>
#include <climits>

namespace vm::compiler::overload
{
    namespace
    {
        bool mayBeNull(const value::ParameterType& argument)
        {
            return argument.nullable || argument.basicType == value::ValueType::NULL_TYPE;
        }

        // The arguments, of which only those at the positions `counts` accepts may be null.
        template<typename Counts>
        std::vector<value::ParameterType> withNullability(std::vector<value::ParameterType> arguments, Counts counts)
        {
            for (size_t i = 0; i < arguments.size(); ++i) {
                arguments[i].nullable = mayBeNull(arguments[i]) && counts(i);
            }
            return arguments;
        }
    }

    OverloadResolver::TypeBindings OverloadResolver::Scope::bindingsOf(const void* candidate) const
    {
        const auto found = callSite.bindings.find(candidate);
        return found == callSite.bindings.end() ? TypeBindings{} : found->second;
    }

    template<typename T>
    CandidateMatch OverloadResolver::matchCandidate(
        const std::shared_ptr<T>& candidate,
        const std::vector<value::ParameterType>& argumentTypes,
        const Scope& scope)
    {
        CandidateMatch match;
        const auto& parameters = getParameters(candidate);

        if (parameters.size() != argumentTypes.size()) {
            match.totalScore = INT_MAX;
            return match;
        }

        // MYT-608: the candidate's own type parameters plus those the receiver leaves open.
        TypeParameterNames open = scope.callSite.open;
        TypeBindings bindings = scope.bindingsOf(candidate.get());
        const auto& own = candidate->getGenericTypeParameters();
        for (size_t i = 0; i < own.size(); ++i) {
            if (own.size() == scope.typeArguments.size()) {
                bindings[own[i].name] = scope.typeArguments[i];
            } else {
                // Spelled apart from a type parameter of the caller with the same name.
                const std::string name = own[i].name + "'";
                bindings[own[i].name] = name;
                open.insert(name);
            }
        }

        match.conversions.reserve(argumentTypes.size());
        for (size_t i = 0; i < argumentTypes.size(); ++i) {
            const auto parameter = boundParameter(parameters[i].second, bindings, scope.callSite.mayBeNull);
            match.conversions.push_back(
                analyzeParameterConversion(argumentTypes[i], parameter, scope.environment, &open));
        }

        match.calculateScore();
        return match;
    }

    template<typename T>
    std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>> OverloadResolver::filterViableCandidates(
        const std::vector<std::shared_ptr<T>>& candidates,
        const std::vector<value::ParameterType>& argumentTypes,
        const Scope& scope)
    {
        std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>> viableMatches;

        for (const auto& candidate : candidates) {
            CandidateMatch match = matchCandidate(candidate, argumentTypes, scope);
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
    bool OverloadResolver::isGeneric(const std::shared_ptr<T>& candidate, const Scope& scope)
    {
        if (!candidate->getGenericTypeParameters().empty()) {
            return true;
        }
        const auto bindings = scope.bindingsOf(candidate.get());
        const auto& parameters = getParameters(candidate);
        return std::any_of(parameters.begin(), parameters.end(), [&](const auto& parameter) {
            const auto names =
                ::types::TypeConversionUtils::typeIdentifiers(boundParameter(parameter.second, bindings).toString());
            return std::any_of(names.begin(), names.end(),
                               [&](const std::string& name) { return scope.callSite.open.contains(name); });
        });
    }

    template<typename T>
    OverloadResolutionResult<T> OverloadResolver::resolveAmong(
        const std::vector<std::shared_ptr<T>>& candidates,
        const std::vector<value::ParameterType>& argumentTypes,
        const Scope& scope)
    {
        const auto best = [&](const std::vector<std::shared_ptr<T>>& overloads) {
            return selectBestCandidate(filterViableCandidates(overloads, argumentTypes, scope));
        };
        if (!scope.typeArguments.empty()) {
            return best(withTypeParameterCount(candidates, scope.typeArguments.size()));
        }
        std::vector<std::shared_ptr<T>> plain;
        std::vector<std::shared_ptr<T>> generic;
        for (const auto& candidate : candidates) {
            (isGeneric(candidate, scope) ? generic : plain).push_back(candidate);
        }
        const auto result = best(plain);
        return result.hasViableCandidates ? result : best(generic);
    }

    template<typename T>
    OverloadResolutionResult<T> OverloadResolver::resolveCall(
        const std::vector<std::shared_ptr<T>>& candidates,
        const std::vector<value::ParameterType>& argumentTypes,
        const Scope& scope)
    {
        auto result = resolveAmong(candidates, withNullability(argumentTypes, [](size_t) { return true; }), scope);
        if (result.hasViableCandidates) {
            return result;
        }
        const auto nullArgument = refusedNull(argumentTypes, [&](const std::vector<value::ParameterType>& arguments) {
            return resolveAmong(candidates, arguments, scope).hasViableCandidates;
        });
        if (nullArgument) {
            result = resolveAmong(candidates, withNullability(argumentTypes, [](size_t) { return false; }), scope);
            result.nullArgument = nullArgument;
        }
        return result;
    }

    std::optional<size_t> OverloadResolver::refusedNull(
        const std::vector<value::ParameterType>& argumentTypes,
        const std::function<bool(const std::vector<value::ParameterType>&)>& fits)
    {
        const auto first = std::find_if(argumentTypes.begin(), argumentTypes.end(), mayBeNull);
        if (first == argumentTypes.end() ||
            !fits(withNullability(argumentTypes, [](size_t) { return false; }))) {
            return std::nullopt;
        }
        for (size_t i = 0; i < argumentTypes.size(); ++i) {
            if (mayBeNull(argumentTypes[i]) &&
                !fits(withNullability(argumentTypes, [i](size_t position) { return position == i; }))) {
                return i;
            }
        }
        // Each null alone has its overload, but none takes them all.
        return static_cast<size_t>(first - argumentTypes.begin());
    }

    OverloadResolutionResult<runtimeTypes::klass::MethodDefinition> OverloadResolver::resolveMethodOverload(
        const std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>& candidates,
        const std::vector<value::ParameterType>& argumentTypes,
        const std::vector<std::string>& typeArguments,
        const environment::Environment& environment,
        const CallSite& callSite)
    {
        return resolveCall(candidates, argumentTypes, Scope{typeArguments, environment, callSite});
    }

    OverloadResolutionResult<runtimeTypes::global::FunctionDefinition> OverloadResolver::resolveFunctionOverload(
        const std::vector<std::shared_ptr<runtimeTypes::global::FunctionDefinition>>& candidates,
        const std::vector<value::ParameterType>& argumentTypes,
        const std::vector<std::string>& typeArguments,
        const environment::Environment& environment,
        const MayBeNull& mayBeNull)
    {
        const CallSite callSite{{}, {}, mayBeNull};
        return resolveCall(candidates, argumentTypes, Scope{typeArguments, environment, callSite});
    }

} // namespace vm::compiler::overload
