#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../../types/UnifiedType.hpp"

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class MethodDefinition;
}

namespace reflection
{
    class ReflectionContext;

    /**
     * @brief MYT-546: where a member's declared type is read, so a bare name
     * can be told from a type parameter (the type bridge tags every bare name
     * GenericParameter: `T`, but also `Person`). A method's own type
     * parameters shadow its class's.
     *
     * MYT-558: `arguments` are the type arguments of the member's declaring
     * view by the owner's type-parameter names (Box<Int>: T -> Int); null or
     * empty for an open view. MemberTypes::handleOf substitutes them; a
     * method's own type parameters are never substituted.
     */
    struct TypeScope
    {
        using Arguments = std::unordered_map<std::string, ::types::UnifiedTypePtr>;

        const runtimeTypes::klass::MethodDefinition* method = nullptr;
        int64_t methodHandle = 0;  // the open (canonical) method id: its type parameters' declarer
        int64_t ownerHandle = 0;   // the open class or interface handle that declares the member
        const Arguments* arguments = nullptr;
    };

    /**
     * @brief MYT-544: the Class handle of a type, for every kind
     *
     *  - an array: its array handle (MYT-600);
     *  - int, float, bool, string, void, lambda: a primitive handle;
     *  - a class: its open handle, or a closed one when parameterized;
     *  - an interface: likewise;
     *  - the built-in Promise (MYT-653): its open handle, or a closed one when
     *    parameterized ("Promise<Done>"); a class or interface the program
     *    declares named Promise wins;
     *  - in a scope (MYT-546), a type parameter of the method or the declaring
     *    class/interface: its type-parameter handle.
     * A class wins over an interface of the same name. Anything else raises
     * ClassNotFoundException. No `?` counts, not even that of a type argument:
     * a Class carries no nullability (MYT-499).
     */
    class TypeMirrorFactory
    {
    public:
        static int64_t handleFor(ReflectionContext& context, const ::types::UnifiedTypePtr& declared,
                                 const std::shared_ptr<environment::Environment>& env,
                                 const TypeScope* scope = nullptr);

        /// Class::forName: TypeNameResolver, then handleFor.
        static int64_t forName(ReflectionContext& context, const std::shared_ptr<environment::Environment>& env,
                               const std::string& typeName);

        /// The handle of class Object, or 0 when it is not loaded.
        static int64_t objectHandle(ReflectionContext& context, const std::shared_ptr<environment::Environment>& env);

        /**
         * @brief The type-parameter handle `name` names in `scope` (the
         * method's first, then the owner's), or 0 when it names none
         */
        static int64_t typeParameterIn(ReflectionContext& context, const std::string& name, const TypeScope& scope);

        /// The type-parameter handles a class or interface handle declares, in order.
        static std::vector<int64_t> typeParametersOf(ReflectionContext& context, int64_t ownerHandle);

        /**
         * @brief Class.getBounds() of a type-parameter handle
         *
         * None declared: [Object]. A bound that is a type parameter in scope
         * (`<T, U extends T>`): that parameter's mirror. A bound that mentions
         * one (`T extends Comparable<T>`): the raw base's mirror (Comparable).
         * Any other bound resolves as Class::forName does.
         */
        static std::vector<int64_t> boundsOf(ReflectionContext& context, int64_t typeParameter,
                                             const std::shared_ptr<environment::Environment>& env);
    };
}
