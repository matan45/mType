#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>
#include "../../environment/registry/ClassDefinition.hpp"

namespace reflection
{
    /// MYT-542: a member found by MemberLookup, with the class that declares it.
    template<typename Definition>
    struct MemberHit
    {
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> owner;
        std::shared_ptr<Definition> definition;
        std::string name;
    };

    using FieldHit = MemberHit<runtimeTypes::klass::FieldDefinition>;
    using MethodHit = MemberHit<runtimeTypes::klass::MethodDefinition>;
    using ConstructorHit = MemberHit<runtimeTypes::klass::ConstructorDefinition>;

    /**
     * @brief MYT-542: field, method and constructor lookup for reflection,
     * reporting the declaring class of every hit
     *
     * Stateless. "Declared" scope is the class itself, every access level;
     * "public" scope walks the superclass chain. The single-member finders
     * return the nearest member whatever its access; callers decide what a
     * non-public hit means (Class.getField: "not public"). Listings filter.
     *
     * Rules:
     *  - fields(public): public fields, own first (instance then static, in
     *    declaration order), then each ancestor's. A name declared at a closer
     *    level, with any access, hides the same name farther up.
     *  - findMethod: instance methods along the chain (own first, overloads in
     *    declaration order, synthetic ones only when no user method matches),
     *    then static methods along the chain; the first one with the arity
     *    wins.
     *  - methodsNamed (MYT-550): every method of the name (and arity) the
     *    scope sees, one per signature: instance methods along the chain
     *    (own first, synthetic after user ones), then static ones; a nearer
     *    method of a signature, of any access, hides a farther one. Callers
     *    pick by parameter types and treat more than one as ambiguous.
     *  - methods(public): public, non-synthetic methods along the chain; an
     *    override (same name and signature) hides the ancestor's method.
     *  - constructors are not inherited.
     */
    class MemberLookup
    {
    public:
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;

        static std::optional<FieldHit> findField(const ClassPtr& cls, const std::string& name, bool declaredOnly);
        static std::vector<FieldHit> fields(const ClassPtr& cls, bool declaredOnly);

        /// MYT-559: calls visit(owner, field, name) for every instance field
        /// an object of `cls` holds, whatever its access: the class's own
        /// fields, then each ancestor's, nearest first (within a class, in its
        /// field map's order). Nothing is hidden: a name a subclass declares
        /// again is visited at both levels, because each declaration has its
        /// own slot (MYT-212). Static fields are not visited. Allocates
        /// nothing: Json's deserializer walks it once per object.
        template<typename Visit>
        static void forEachInstanceField(const ClassPtr& cls, Visit&& visit)
        {
            size_t depth = 0;
            for (auto level = cls; level && depth < MAX_CHAIN; level = level->getParentClass(), ++depth)
            {
                for (const auto& [name, field] : level->getInstanceFields())
                {
                    visit(level, field, name);
                }
            }
        }

        static std::optional<MethodHit> findMethod(const ClassPtr& cls, const std::string& name,
                                                   size_t paramCount, bool declaredOnly);
        static std::vector<MethodHit> methods(const ClassPtr& cls, bool declaredOnly);
        static std::vector<MethodHit> methodsNamed(const ClassPtr& cls, const std::string& name,
                                                   std::optional<size_t> arity, bool declaredOnly);

        static std::optional<ConstructorHit> findConstructor(const ClassPtr& cls, size_t paramCount);
        static std::vector<ConstructorHit> constructors(const ClassPtr& cls, bool declaredOnly);

        /// Whether `cls` is `ancestor` or one of its subclasses.
        static bool isSameOrSubclass(const ClassPtr& cls, const runtimeTypes::klass::ClassDefinition* ancestor);

    private:
        // The class and all its ancestors.
        static constexpr size_t MAX_CHAIN = 1 + constants::security::MAX_INHERITANCE_DEPTH;

        // The class and its ancestors, nearest first (bounded depth).
        static std::vector<ClassPtr> chainOf(const ClassPtr& cls);

        // `seen`: field names declared at closer levels (hiding), or the
        // signature keys of methods already listed (overrides).
        static void appendOwnFields(const ClassPtr& level, bool declaredOnly, std::unordered_set<std::string>& seen,
                                    std::vector<FieldHit>& out);
        static void appendOwnMethods(const ClassPtr& level, bool declaredOnly, std::unordered_set<std::string>& seen,
                                     std::vector<MethodHit>& out);
    };
}
