#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include "../../../constants/SecurityConstants.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::types
{
    /**
     * MYT-600: views a parameterized type as one of its supertypes, carrying the
     * type arguments along `extends` / `implements`:
     *   ArrayList<Num>          as List       -> List<Num>
     *   StringIntCache          as Repository -> Repository<Int,String>
     *   (StringIntCache implements CacheStore<String,Int,String>,
     *    CacheStore<K,V,M> extends Repository<V,K>)
     *
     * Each step substitutes the step's declared type parameters with its
     * arguments (TypeSubstitutionService::resolveGenericType), so the result is
     * spelled without spaces after ','. nullopt when the target is not a
     * supertype, or a step on the way is raw, has the wrong number of
     * arguments, or names an unknown type: callers treat that as "unknown".
     */
    class SupertypeProjector
    {
    public:
        explicit SupertypeProjector(const environment::Environment& environment);

        std::optional<std::string> project(const std::string& sourceType, const std::string& targetBase) const;

        // MYT-603: the type parameters of `ownerBase` bound to the arguments of
        // `receiverType` viewed as `ownerBase`: "Bx<Num>" as Bx -> {T: Num};
        // "Sub" (Sub extends Bx<Num>) as Bx -> {T: Num}. Used to substitute a
        // member's declared type. nullopt for a raw receiver (`this` inside a
        // generic class) or when ownerBase is not a supertype.
        std::optional<std::unordered_map<std::string, std::string>> ownerBindings(
            const std::string& receiverType,
            const std::string& ownerBase) const;

        // The one substitution step every supertype walk shares (MYT-607:
        // also InterfaceRegistrar's implements-check).
        //
        // The type's declared type parameters bound to its arguments; nullopt
        // for an unknown type or when the arguments do not fit the parameters
        // (raw use or an arity error).
        std::optional<std::unordered_map<std::string, std::string>> bindParameters(
            const std::string& baseName,
            const std::vector<std::string>& arguments) const;

        // The type's direct supertypes with `bindings` substituted in
        // ("AbstractList<E>" with {E: Num} -> "AbstractList<Num>"). A class
        // lists its parent first, then its `implements`; an interface its
        // `extends`. Empty bindings return the supertypes as declared.
        std::vector<std::string> substitutedSupertypes(
            const std::string& baseName,
            const std::unordered_map<std::string, std::string>& bindings) const;

        // The supertype `targetBase` of a type and the steps up to it.
        struct Supertype
        {
            std::string type;
            int steps;
        };

        // The longest way up, so a type is always nearer than its own
        // supertypes, also when a class repeats one of them in `implements`.
        // A raw type gives its supertypes as they are declared.
        std::optional<Supertype> farthest(const std::string& sourceType, const std::string& targetBase) const;

    private:
        // Up the classes, over to an interface and up its `extends`.
        static constexpr size_t MAX_DEPTH = 2 * constants::security::MAX_INHERITANCE_DEPTH + 1;

        const environment::Environment& environment;
        ::types::TypeSubstitutionService substitution;

        std::optional<std::string> projectFrom(
            const std::string& sourceType,
            const std::string& targetBase,
            std::unordered_set<std::string>& visited,
            size_t depth) const;

        std::optional<Supertype> farthestFrom(
            const std::string& sourceType,
            const std::string& targetBase,
            std::unordered_map<std::string, std::optional<Supertype>>& known,
            size_t depth) const;

        // Direct supertypes as declared ("AbstractList<E>", "List<E>").
        std::vector<std::string> directSupertypes(const std::string& baseName) const;
    };
}
