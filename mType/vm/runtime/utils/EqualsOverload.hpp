#pragma once
#include <memory>
#include <span>
#include <string>
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }
namespace runtimeTypes::klass
{
    class ClassDefinition;
    class MethodDefinition;
}

namespace vm::runtime::utils
{
    /**
     * A class with `equals(Point other)` and no `equals(Object)` runs the
     * former for a call through Object or a type parameter. It must not when
     * the argument is no Point: the body reads Point's fields. Object's own
     * equals answers then.
     */
    class EqualsOverload
    {
    public:
        // Whether the call `callName` chose `method` without knowing that the
        // argument fits its parameter.
        [[nodiscard]] static bool needsArgumentCheck(const std::string& callName,
                                                     const runtimeTypes::klass::MethodDefinition& method);

        // Whether `method`, found for `callName`, must not run on `args`.
        [[nodiscard]] static bool rejects(const std::string& callName,
                                          const runtimeTypes::klass::MethodDefinition* method,
                                          std::span<const value::Value> args,
                                          const std::shared_ptr<environment::Environment>& env);

        // The class the parameter names, null for an interface or a primitive.
        [[nodiscard]] static const runtimeTypes::klass::ClassDefinition* parameterClass(
            const runtimeTypes::klass::MethodDefinition& method, const environment::Environment& env);

        // The class of an object argument, null for any other value.
        [[nodiscard]] static const runtimeTypes::klass::ClassDefinition* classOf(const value::Value& argument);
    };
}
