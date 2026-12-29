#include "OverloadResolver.hpp"
#include <cstddef>
#include "CandidateBounds.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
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

        bool hasTarget(const value::ParameterType& argument)
        {
            return argument.typeForTarget ||
                (argument.literalElements &&
                 std::any_of(argument.literalElements->begin(), argument.literalElements->end(), hasTarget));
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
                const std::string name = openName(own[i].name);
                bindings[own[i].name] = name;
                open.insert(name);
            }
        }

        match.conversions.reserve(argumentTypes.size());
        for (size_t i = 0; i < argumentTypes.size(); ++i) {
            const auto parameter = boundParameter(parameters[i].second, bindings, scope.callSite.caller.mayBeNull);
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

        const auto bestMatches = CandidateMatch::unbeaten(viableMatches, [](const auto& viable) -> const CandidateMatch& {
            return viable.second;
        });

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
    std::optional<std::string> OverloadResolver::brokenBound(
        const std::shared_ptr<T>& candidate,
        const std::vector<value::ParameterType>& argumentTypes,
        const Scope& scope)
    {
        const auto* validator = scope.callSite.caller.validator;
        const auto& own = candidate->getGenericTypeParameters();
        if (!validator || !CandidateBounds::hasBounds(own)) {
            return std::nullopt;
        }
        const auto& parameters = getParameters(candidate);
        const std::string signature = runtimeTypes::klass::SignatureUtils::generateTypeSignature(parameters);
        const std::string name = "'" + candidate->getName() + "(" + signature + ")'";
        return CandidateBounds(scope.environment, *validator)
            .violation({name, own, scope.bindingsOf(candidate.get()), parameters}, argumentTypes, scope.typeArguments);
    }

    template<typename T>
    OverloadResolutionResult<T> OverloadResolver::selectWithinBounds(
        std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>> viableMatches,
        const std::vector<value::ParameterType>& argumentTypes,
        const Scope& scope)
    {
        const auto isBroken = [&](const std::shared_ptr<T>& candidate) {
            return brokenBound(candidate, argumentTypes, scope).has_value();
        };
        auto best = selectBestCandidate(viableMatches);
        const bool keepsBounds = best.isAmbiguous
            ? std::none_of(best.ambiguousCandidates.begin(), best.ambiguousCandidates.end(), isBroken)
            : !best.selectedOverload || !isBroken(best.selectedOverload);
        if (keepsBounds) {
            return best;
        }
        std::vector<std::string> brokenBounds;
        std::erase_if(viableMatches, [&](const auto& match) {
            auto broken = brokenBound(match.first, argumentTypes, scope);
            if (broken) {
                brokenBounds.push_back(std::move(*broken));
                return true;
            }
            return false;
        });
        best = selectBestCandidate(viableMatches);
        if (!best.hasViableCandidates) {
            best.brokenBounds = std::move(brokenBounds);
        }
        return best;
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
            return selectWithinBounds(filterViableCandidates(overloads, argumentTypes, scope), argumentTypes, scope);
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
        if (std::none_of(argumentTypes.begin(), argumentTypes.end(), hasTarget)) {
            return resolveTyped(candidates, argumentTypes, scope);
        }
        std::vector<value::ParameterType> own;
        for (const auto& argument : argumentTypes) {
            own.push_back(argument.withoutTarget());
        }
        auto byOwnTypes = resolveTyped(candidates, own, scope);
        if (byOwnTypes.hasViableCandidates && !byOwnTypes.nullArgument) {
            return byOwnTypes;
        }
        auto byTargets = resolveTyped(candidates, argumentTypes, scope);
        return byTargets.hasViableCandidates && !byTargets.nullArgument ? byTargets : byOwnTypes;
    }

    template<typename T>
    OverloadResolutionResult<T> OverloadResolver::resolveTyped(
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
        if (!result.brokenBounds.empty()) {
            const auto counted = scope.typeArguments.empty()
                ? candidates : withTypeParameterCount(candidates, scope.typeArguments.size());
            result.selectedOverload = soleWithParameterCount(counted, argumentTypes.size());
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
        const Caller& caller)
    {
        const CallSite callSite{{}, {}, caller};
        return resolveCall(candidates, argumentTypes, Scope{typeArguments, environment, callSite});
    }

} // namespace vm::compiler::overload
