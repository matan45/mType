#include "VirtualMachine.hpp"
#include <cstddef>
#include "../../errors/RuntimeException.hpp"
#include "../../errors/ClassNotFoundException.hpp"
#include "../../errors/FieldNotFoundException.hpp"
#include "../../errors/NullPointerException.hpp"
#include "../../errors/ScriptException.hpp"
#include "../../value/NativeStoreCall.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../reflection/core/FieldAccessor.hpp"
#include "utils/FinalFieldStore.hpp"
#include "utils/InteropExceptionDecorator.hpp"

namespace vm::runtime
{
    value::Value VirtualMachine::getField(std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                                          const std::string& fieldName)
    {
        try
        {
            if (!instance)
            {
                throw errors::NullPointerException("Cannot access field '" + fieldName + "' on null object");
            }

            auto fieldDef = instance->getField(fieldName);
            if (!fieldDef)
            {
                throw errors::FieldNotFoundException(fieldName, instance->getClassDefinition()->getName());
            }

            // A map's or set's own fields are empty while a native store
            // holds its entries.
            value::NativeStoreCall::release(*instance, environment.get());
            // MYT-658: the instance's slot (the definition holds the class
            // default), or a static field's one value.
            return instance->getFieldValue(fieldName);
        }
        catch (errors::ScriptException& e)
        {
            // MYT-46: attribute the failure to the innermost script call
            // frame, if any. Pure-C++ callers (empty stack) get header-only
            // diagnostics, which is correct.
            utils::decorateFromCallStack(e, callStack, program, loadedPrograms);
            throw;
        }
    }

    void VirtualMachine::setField(std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                                  const std::string& fieldName,
                                  const value::Value& value)
    {
        try
        {
            if (!instance)
            {
                throw errors::NullPointerException("Cannot set field '" + fieldName + "' on null object");
            }

            auto fieldDef = instance->getField(fieldName);
            if (!fieldDef)
            {
                throw errors::FieldNotFoundException(fieldName, instance->getClassDefinition()->getName());
            }

            value::NativeStoreCall::release(*instance, environment.get());
            // MYT-632: one rule for every store route.
            if (utils::finalField::storeWouldReassign(*instance, *fieldDef, fieldName))
            {
                throw errors::RuntimeException(utils::finalField::message(fieldName));
            }

            // MYT-658: the compiler checks a script's store; a host's is
            // checked here, as Field.set checks one. ObjectInstance::setField
            // routes a static field to its definition.
            instance->setField(fieldName, reflection::FieldAccessor::convertForStore(
                environment, value::Value(instance), fieldName, value));
        }
        catch (errors::ScriptException& e)
        {
            utils::decorateFromCallStack(e, callStack, program, loadedPrograms);
            throw;
        }
    }

    value::Value VirtualMachine::getStaticField(const std::string& className, const std::string& fieldName)
    {
        try
        {
            auto classDef = environment->findClass(className);
            if (!classDef)
            {
                throw errors::ClassNotFoundException(className);
            }

            auto fieldDef = classDef->getField(fieldName);
            if (!fieldDef || !fieldDef->isStatic())
            {
                throw errors::FieldNotFoundException(fieldName, className);
            }

            return fieldDef->getValue();
        }
        catch (errors::ScriptException& e)
        {
            utils::decorateFromCallStack(e, callStack, program, loadedPrograms);
            throw;
        }
    }

    void VirtualMachine::setStaticField(const std::string& className,
                                        const std::string& fieldName,
                                        const value::Value& value)
    {
        try
        {
            auto classDef = environment->findClass(className);
            if (!classDef)
            {
                throw errors::ClassNotFoundException(className);
            }

            auto fieldDef = classDef->getField(fieldName);
            if (!fieldDef || !fieldDef->isStatic())
            {
                throw errors::FieldNotFoundException(fieldName, className);
            }

            if (fieldDef->isFinal() && fieldDef->isInitialized())
            {
                throw errors::RuntimeException("Cannot assign to final static field '" + fieldName + "'");
            }

            // MYT-730: checked as setField's value is; compiled code reads the
            // slot by its declared type.
            fieldDef->setValue(
                reflection::FieldAccessor::convertForStaticStore(environment, classDef, fieldName, value));
        }
        catch (errors::ScriptException& e)
        {
            utils::decorateFromCallStack(e, callStack, program, loadedPrograms);
            throw;
        }
    }
}
