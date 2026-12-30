#pragma once
#include <memory>
#include <span>
#include <string>
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }
namespace runtimeTypes::klass
{
    class MethodDefinition;
    class ObjectInstance;
}

namespace vm::runtime::utils
{
    /**
     * A class with `equals(Point other)` and no `equals(Object)` runs the
     * former for a call through Object or a type parameter. It must not when
     * the argument is no Point: the body reads Point's fields. Object's own
     * equals answers then. For `equals(T other)` the argument must be what
     * the receiver binds T to, or else T's bound.
     */
    class EqualsOverload
    {
    public:
        // Whether the call `callName` chose `method` without knowing that the
        // argument fits its parameter.
        [[nodiscard]] static bool needsArgumentCheck(const std::string& callName,
                                                     const runtimeTypes::klass::MethodDefinition& method);

        using Found = runtimeTypes::klass::ClassDefinition::MethodLookupResult;

        // Whether the method `found` for `callName` must not run on `args`.
        [[nodiscard]] static bool rejects(const std::string& callName, const Found& found,
                                          const runtimeTypes::klass::ObjectInstance& receiver,
                                          std::span<const value::Value> args,
                                          const std::shared_ptr<environment::Environment>& env);

        // The class the parameter names, null for an interface, a primitive or
        // a type parameter: what that stands for differs between receivers.
        [[nodiscard]] static const runtimeTypes::klass::ClassDefinition* parameterClass(
            const Found& found, const environment::Environment& env);

        // Whether `argument` is an object of exactly `argumentClass`.
        [[nodiscard]] static bool isExactly(const value::Value& argument,
                                            const runtimeTypes::klass::ClassDefinition* argumentClass);
    };
}
