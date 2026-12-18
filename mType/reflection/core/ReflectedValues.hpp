#pragma once

#include <memory>
#include <optional>
#include <string>
#include "../../value/ValueType.hpp"

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace reflection
{
    /**
     * @brief MYT-550 / MYT-553: what reflection asks of a runtime value: its
     * class, the name a message gives its type, and its box
     *
     * Shared by InvocationBinder (receivers and arguments of invoke) and
     * FieldAccessor (receivers and values of Field.get / Field.set).
     */
    class ReflectedValues
    {
    public:
        /// The class of an object, stack object or value object; null for anything else.
        static const runtimeTypes::klass::ClassDefinition* classOf(const value::Value& v);

        /// What a message calls the runtime type of `v` ("int", "null", "Label", "array").
        static std::string typeNameOf(const value::Value& v);

        /// A raw primitive as its box (a ValueObject, as compiled boxing makes
        /// it); nullopt when `v` is not one or its box class is not loaded.
        static std::optional<value::Value> boxed(const value::Value& v,
                                                 const std::shared_ptr<environment::Environment>& env);

        /// Whether `cls` is `ancestor` or extends it (a bounded walk).
        static bool isSameOrSubclass(const runtimeTypes::klass::ClassDefinition& cls,
                                     const runtimeTypes::klass::ClassDefinition& ancestor);
    };
}
