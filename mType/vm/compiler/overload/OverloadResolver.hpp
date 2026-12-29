#pragma once

#include <algorithm>
#include <climits>
#include <cstddef>
#include <functional>
#include <iterator>
#include <vector>
#include <string>
#include <memory>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include "../../../value/ParameterType.hpp"
#include "../../../value/ValueType.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/FunctionDefinition.hpp"
#include "../../../errors/SourceLocation.hpp"

namespace environment { class Environment; }
namespace runtimeTypes::klass { class ClassDefinition; }
namespace vm::compiler::types { class TypeValidator; }

namespace vm::compiler::overload
{
    /**
     * Enumeration of conversion types, ordered by preference
     * Lower values indicate better/more specific matches
     */
    enum class ConversionType
    {
        EXACT_MATCH = 0,           // Perfect type match
        NUMERIC_WIDENING = 1,      // int -> float
        AUTO_BOXING = 2,           // int -> Int, float -> Float
        INHERITANCE = 3,           // Child -> Parent class
        UNBOXING = 5,              // Int -> int; after a supertype, as in Java (MYT-721)
        GENERIC_PARAMETER = 10,    // Match to generic type parameter (T, K, etc.) - lower priority than specific types
        INCOMPATIBLE = 999         // No valid conversion
    };

    /**
     * Result of conversion analysis for a single parameter
     */
    struct ParameterConversion
    {
        ConversionType conversionType;
        int inheritanceDistance;   // Number of steps in inheritance chain (0 for exact match)

        ParameterConversion(ConversionType type = ConversionType::INCOMPATIBLE, int distance = 0)
            : conversionType(type), inheritanceDistance(distance) {}

        // Check if conversion is valid
        bool isValid() const { return conversionType != ConversionType::INCOMPATIBLE; }

        // Comparison for ranking (lower is better)
        bool isBetterThan(const ParameterConversion& other) const;
    };

    /**
     * Result of matching a candidate against argument types
     */
    struct CandidateMatch
    {
        std::vector<ParameterConversion> conversions;
        int totalScore;  // Lower is better

        CandidateMatch() : totalScore(INT_MAX) {}

        // Check if all parameters can be converted
        bool isViable() const;

        // Calculate total score based on conversions
        void calculateScore();

        // Comparison for ranking
        bool isBetterThan(const CandidateMatch& other) const;

        // Check if equally good (ambiguous)
        bool isEquivalentTo(const CandidateMatch& other) const;

        // Those of `candidates` that no other one beats: the best, or all that
        // tie. compute(int,float) and compute(float,int) tie for (int,int): each
        // wins one argument. `matchOf` gives a candidate's match.
        template <typename Candidate, typename MatchOf>
        static std::vector<Candidate> unbeaten(const std::vector<Candidate>& candidates, MatchOf matchOf)
        {
            std::vector<Candidate> best;
            std::copy_if(candidates.begin(), candidates.end(), std::back_inserter(best), [&](const auto& candidate) {
                return std::none_of(candidates.begin(), candidates.end(), [&](const auto& other) {
                    return matchOf(other).isBetterThan(matchOf(candidate));
                });
            });
            return best;
        }
    };

    /**
     * Result of overload resolution
     */
    template<typename T>
    struct OverloadResolutionResult
    {
        std::shared_ptr<T> selectedOverload;
        std::vector<std::shared_ptr<T>> ambiguousCandidates;  // Empty if not ambiguous
        std::vector<std::shared_ptr<T>> viableCandidates;     // All viable but not best
        bool isAmbiguous;
        bool hasViableCandidates;
        // MYT-750: set when the overloads fit only as long as null does not
        // count: the position of the argument that may be null.
        std::optional<size_t> nullArgument;
        // When none is viable: what is wrong with those that the arguments fit
        // but for a bound of a type parameter (CandidateBounds). The only one
        // for so many arguments is selected all the same: its call is refused.
        std::vector<std::string> brokenBounds;

        OverloadResolutionResult()
            : selectedOverload(nullptr), isAmbiguous(false), hasViableCandidates(false) {}
    };

    // The overload that a method call runs, and those it was chosen from.
    struct MethodChoice
    {
        std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>> candidates;
        OverloadResolutionResult<runtimeTypes::klass::MethodDefinition> result;
    };

    /**
     * Service for resolving method and function overloads
     * Implements best match algorithm with conversion ranking
     */
    class OverloadResolver
    {
    public:
        // MYT-608: names declared as type parameters where the candidates are
        // visible. A parameter type is a type parameter only when the
        // candidate or this scope declares it (never by its spelling: a
        // two-letter class like `Bx` is a class).
        using TypeParameterNames = std::unordered_set<std::string>;
        using TypeBindings = std::unordered_map<std::string, std::string>;

        // Whether a type parameter of the code a call is in may stand for a
        // type with null; without one, there are no such type parameters.
        using MayBeNull = std::function<bool(const std::string&)>;

        // The code a call is in.
        struct Caller
        {
            MayBeNull mayBeNull;
            // Knows its type parameters and their bounds; without one, the
            // bounds of the overloads are not checked.
            const types::TypeValidator* validator = nullptr;
        };

        // MYT-750: how the parameter types of the overloads read where the call
        // is: `remove(T)` of an L<Int> is compared as `remove(Int)`.
        struct CallSite
        {
            // Of each method, the type parameters of the class that declares it.
            std::unordered_map<const void*, TypeBindings> bindings;
            // What stands in the bindings for those the receiver does not bind
            // (a raw type, a static call): they take any object. "T'", so that
            // it is no class or type parameter T of another candidate.
            TypeParameterNames open;
            Caller caller;
        };

        // `receiverType` is the static type of the receiver, "L<Int>"; "" for a static call.
        static CallSite callSite(
            const std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>& candidates,
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::string& receiverType,
            const environment::Environment& environment);

        /**
         * The overload a call runs (MYT-744: one rule for the call and for the
         * inference of its type).
         * - Without explicit type arguments: the best of the overloads that
         *   have no type parameters of their own; when none of these takes
         *   the arguments, the best of the generic ones. A type parameter of
         *   the class counts as the type the receiver binds it to.
         * - An argument that may be null fits no parameter that takes none
         *   (MYT-750). When no overload takes the null, the result is the one
         *   without it, and names the argument.
         * - With type arguments: the best of the overloads with as many type
         *   parameters, whose parameter types are read with the arguments
         *   (`Fn<T>` is `Fn<Int>` in `go<Int>(...)`).
         * - A call among the arguments has the type it has by itself, and the
         *   one that a parameter asks for (ParameterType::typeForTarget) only
         *   when no overload takes that.
         * - An overload with a bound that the type arguments break, written or
         *   inferred from the arguments, does not count (CandidateBounds).
         *
         * @param candidates The overloads
         * @param argumentTypes Actual argument types at call site
         * @param typeArguments Explicit type arguments, empty when there are none
         * @return Resolution result with selected overload or ambiguity information
         */
        static OverloadResolutionResult<runtimeTypes::klass::MethodDefinition> resolveMethodOverload(
            const std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>& candidates,
            const std::vector<value::ParameterType>& argumentTypes,
            const std::vector<std::string>& typeArguments,
            const environment::Environment& environment,
            const CallSite& callSite);

        static OverloadResolutionResult<runtimeTypes::global::FunctionDefinition> resolveFunctionOverload(
            const std::vector<std::shared_ptr<runtimeTypes::global::FunctionDefinition>>& candidates,
            const std::vector<value::ParameterType>& argumentTypes,
            const std::vector<std::string>& typeArguments,
            const environment::Environment& environment,
            const Caller& caller = {});

        // MYT-750: the argument whose null is the reason that no overload
        // `fits`; nullopt when the arguments do not fit without null either.
        static std::optional<size_t> refusedNull(
            const std::vector<value::ParameterType>& argumentTypes,
            const std::function<bool(const std::vector<value::ParameterType>&)>& fits);

        // The overloads with `count` type parameters. When there is none, all of
        // them: the check of the call's type arguments then names the mistake.
        template<typename T>
        static std::vector<std::shared_ptr<T>> withTypeParameterCount(
            const std::vector<std::shared_ptr<T>>& overloads, size_t count)
        {
            std::vector<std::shared_ptr<T>> matching;
            for (const auto& overload : overloads) {
                if (overload->getGenericTypeParameters().size() == count) {
                    matching.push_back(overload);
                }
            }
            return matching.empty() ? overloads : matching;
        }

        // MYT-608: the only one of them that takes `count` arguments; nullptr
        // when none or several do. A call that fits no overload is one of it:
        // its checks name the mistake ("parameter 1 expects Bx<Num> but got
        // Bx<Tag>") instead of "no matching overload".
        template<typename T>
        static std::shared_ptr<T> soleWithParameterCount(
            const std::vector<std::shared_ptr<T>>& overloads, size_t count)
        {
            std::shared_ptr<T> only;
            for (const auto& overload : overloads) {
                if (getParameters(overload).size() != count) {
                    continue;
                }
                if (only) {
                    return nullptr;
                }
                only = overload;
            }
            return only;
        }

        /**
         * A declared parameter type as the ranking compares it: with `bindings`
         * ({T: Int}) put in, and an array named as one (a free function's
         * `Apple[]` is recorded as a class of that name).
         */
        static value::ParameterType boundParameter(value::ParameterType parameter, const TypeBindings& bindings,
                                                   const MayBeNull& mayBeNull = {});

        /**
         * Analyze conversion required for a single parameter. `typeParameters`
         * are the names that stand for any type; without them, one capital
         * letter that names no class counts as one.
         */
        static ParameterConversion analyzeParameterConversion(
            const value::ParameterType& argumentType,
            const value::ParameterType& parameterType,
            const environment::Environment& environment,
            const TypeParameterNames* typeParameters = nullptr);

        /**
         * Analyze conversion using type names
         */
        static ParameterConversion analyzeParameterConversion(
            const std::string& argumentTypeName,
            const std::string& parameterTypeName,
            const environment::Environment& environment,
            const TypeParameterNames* typeParameters = nullptr);

        /**
         * Convert type name string to ParameterType
         */
        static value::ParameterType typeNameToParameterType(const std::string& typeName);

        /**
         * Check if one type can be converted to another
         */
        static ConversionType getConversionType(
            const value::ParameterType& from,
            const value::ParameterType& to,
            const environment::Environment& environment,
            const TypeParameterNames* typeParameters = nullptr);

    private:
        // What a call is resolved with, the same for each of its candidates.
        struct Scope
        {
            const std::vector<std::string>& typeArguments;
            const environment::Environment& environment;
            const CallSite& callSite;

            [[nodiscard]] TypeBindings bindingsOf(const void* candidate) const;
        };

        // What stands for a type parameter that nothing binds: spelled apart
        // from a class, and from a type parameter of the caller, of that name.
        static std::string openName(const std::string& typeParameter) { return typeParameter + "'"; }

        // Whether null, or an argument that may be null, goes into the parameter.
        static bool takesNull(const value::ParameterType& parameter, const environment::Environment& environment,
                              const TypeParameterNames* typeParameters);

        /**
         * An object argument for a parameter that is one of its supertypes:
         * a class or interface reached over any number of steps. A nearer
         * supertype ranks better, an interface better than a class at the
         * same distance, and Object last.
         */
        static ParameterConversion supertypeConversion(
            const value::ParameterType& argumentType,
            const value::ParameterType& parameterType,
            const environment::Environment& environment,
            const TypeParameterNames* typeParameters);

        // The conversion of what `argumentType` is where the parameter's type is
        // expected; an invalid one when it has only its own type.
        static ParameterConversion targetConversion(
            const value::ParameterType& argumentType,
            const value::ParameterType& parameterType,
            const environment::Environment& environment,
            const TypeParameterNames* typeParameters);

        // The `Apple[]` of an `Apple[][]`.
        static value::ParameterType elementType(const value::ParameterType& array);

        // An array for another array type, as TypeValidator::classifyObjectAssignment
        // checks the overload that is chosen: `Dog[]` is no `Animal[]`, and a
        // type parameter as the element takes any object.
        static ConversionType arrayConversion(
            const value::ParameterType& from,
            const value::ParameterType& to,
            const environment::Environment& environment,
            const TypeParameterNames* typeParameters);

        // An array literal fits every array type all its elements fit, and as
        // well as the worst of them does.
        static ParameterConversion literalConversion(
            const value::ParameterType& literal,
            const value::ParameterType& arrayParameter,
            const environment::Environment& environment,
            const TypeParameterNames* typeParameters);

        // MYT-744: a lambda fits an interface with one method that takes as
        // many parameters; a type parameter and Object take any, and rank behind.
        static ParameterConversion lambdaConversion(
            size_t parameterCount,
            const value::ParameterType& parameterType,
            const environment::Environment& environment,
            const TypeParameterNames* typeParameters);

        template<typename T>
        static OverloadResolutionResult<T> resolveCall(
            const std::vector<std::shared_ptr<T>>& candidates,
            const std::vector<value::ParameterType>& argumentTypes,
            const Scope& scope);

        // The same for one reading of the calls among the arguments.
        template<typename T>
        static OverloadResolutionResult<T> resolveTyped(
            const std::vector<std::shared_ptr<T>>& candidates,
            const std::vector<value::ParameterType>& argumentTypes,
            const Scope& scope);

        // The same for one reading of the arguments' nullability, too.
        template<typename T>
        static OverloadResolutionResult<T> resolveAmong(
            const std::vector<std::shared_ptr<T>>& candidates,
            const std::vector<value::ParameterType>& argumentTypes,
            const Scope& scope);

        static bool isTypeParameter(const std::string& typeName, const environment::Environment& environment,
                                    const TypeParameterNames* typeParameters);

        // Whether the overload has type parameters, or names one of its class
        // that the receiver does not bind.
        template<typename T>
        static bool isGeneric(const std::shared_ptr<T>& candidate, const Scope& scope);

        /**
         * Match a candidate definition against argument types
         */
        template<typename T>
        static CandidateMatch matchCandidate(
            const std::shared_ptr<T>& candidate,
            const std::vector<value::ParameterType>& argumentTypes,
            const Scope& scope);

        /**
         * Filter viable candidates (those that can accept the arguments)
         */
        template<typename T>
        static std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>> filterViableCandidates(
            const std::vector<std::shared_ptr<T>>& candidates,
            const std::vector<value::ParameterType>& argumentTypes,
            const Scope& scope);

        /**
         * Select best candidate from viable matches
         */
        template<typename T>
        static OverloadResolutionResult<T> selectBestCandidate(
            const std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>>& viableMatches);

        // The best of those whose bounds the call keeps. Asks the best ones
        // first: usually they do, and with many overloads no other is asked.
        template<typename T>
        static OverloadResolutionResult<T> selectWithinBounds(
            std::vector<std::pair<std::shared_ptr<T>, CandidateMatch>> viableMatches,
            const std::vector<value::ParameterType>& argumentTypes,
            const Scope& scope);

        // What is wrong with the type arguments that the call gives the candidate.
        template<typename T>
        static std::optional<std::string> brokenBound(
            const std::shared_ptr<T>& candidate,
            const std::vector<value::ParameterType>& argumentTypes,
            const Scope& scope);

        /**
         * Get parameters from MethodDefinition (skips 'this' for instance methods)
         */
        static std::vector<std::pair<std::string, value::ParameterType>> getParameters(
            const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method);

        /**
         * Get parameters from FunctionDefinition
         */
        static const std::vector<std::pair<std::string, value::ParameterType>>& getParameters(
            const std::shared_ptr<runtimeTypes::global::FunctionDefinition>& function);
    };

} // namespace vm::compiler::overload
