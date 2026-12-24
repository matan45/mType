#pragma once
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>
#include "InterfaceDefinition.hpp"
#include "../../types/UnifiedType.hpp"

namespace runtimeTypes::klass
{
    /**
     * A method of an interface as another interface sees it: the type
     * parameters of the declaring interface bound, and the method's own ones
     * written by position ("#0"), so that `<A> m(A x)` equals `<T> m(T x)`.
     */
    class BoundSignature
    {
    public:
        using Bindings = std::unordered_map<std::string, std::string>;

        struct Type
        {
            std::string name;  // without spaces and any `?`
            bool isNullable;
        };

        explicit BoundSignature(const MethodSignature& signature, Bindings bindings = {});

        [[nodiscard]] const Type& returnType() const { return result; }
        [[nodiscard]] const Type& parameter(size_t index) const { return parameters[index]; }

        // Whether this method is the same one and keeps what `other` promises:
        // it takes null where the other does, and gives none where the other
        // gives none.
        [[nodiscard]] bool answersFor(const BoundSignature& other) const;

    private:
        std::string name;
        size_t typeParameterCount;
        Type result;
        std::vector<Type> parameters;

        [[nodiscard]] static Type typeOf(const ::types::UnifiedTypePtr& type, bool isNullable,
                                         const Bindings& bindings);
    };
}
