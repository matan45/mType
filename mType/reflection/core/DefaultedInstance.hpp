#pragma once

#include <memory>
#include "../../value/ValueType.hpp"

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class FieldDefinition;
    class ObjectInstance;
}

namespace reflection
{
    /**
     * @brief An instance of a script class built natively, without running a
     * constructor (MYT-541 exceptions, MYT-543 mirrors)
     *
     * Every instance field the class and its ancestors declare is set to its
     * declared initial value, or to its type's default (0, 0.0, false, "",
     * null), parent fields first, each through the slot of the class that
     * declares it. The caller then writes the fields that matter. The
     * instance is not registered with the GC: a caller that stores a
     * reference to another script object in it registers it
     * (ObjectInstance::registerWithGC; MYT-552's InvocationTargetException).
     */
    class DefaultedInstance
    {
    public:
        static std::shared_ptr<runtimeTypes::klass::ObjectInstance> create(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef);

        /// The value create() gives `field` (MYT-662: also a field that a
        /// deserialized object's JSON leaves out).
        static value::Value initialValueOf(const runtimeTypes::klass::FieldDefinition& field);
    };
}
