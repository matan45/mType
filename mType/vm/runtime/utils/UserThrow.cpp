#include "UserThrow.hpp"

#include <string>

#include "ErrorLocationHelper.hpp"
#include "FrameTrace.hpp"
#include "NullCheckUtils.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../errors/UserException.hpp"
#include "../VirtualMachine.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        bool inheritsFromException(const auto& classDef)
        {
            if (classDef->getName() == "Exception")
                return true;
            auto currentClass = classDef;
            while (currentClass && currentClass->hasParentClass())
            {
                currentClass = currentClass->getParentClass();
                if (currentClass && currentClass->getName() == "Exception")
                    return true;
            }
            return false;
        }
    }

    void throwUserValue(const VirtualMachine& vm, const value::Value& exceptionValue)
    {
        const FrameTrace trace(vm);
        const auto throwLocation = trace.place().value_or(errors::SourceLocation());

        if (isNullValue(exceptionValue))
        {
            const std::string message = "Cannot throw null";
            const auto raised = ErrorLocationHelper::makeUserExceptionInstance(
                vm.getEnvironment(), "NullPointerException", message);
            if (!raised)
            {
                throw errors::RuntimeException(message, throwLocation);
            }
            throwUserValue(vm, raised->value);
        }

        // Only Exception objects (or subclasses) can be thrown.
        if (!value::isObject(exceptionValue))
        {
            throw errors::RuntimeException("Only classes that inherit from Exception can be thrown", throwLocation);
        }

        const auto& objInstance = value::asObject(exceptionValue);
        if (objInstance && !inheritsFromException(objInstance->getClassDefinition()))
        {
            throw errors::RuntimeException("Can only throw objects that inherit from Exception class, got: "
                                               + objInstance->getClassDefinition()->getName(),
                                           throwLocation);
        }

        std::string typeName = objInstance ? objInstance->getTypeName() : "Exception";
        if (objInstance)
        {
            objInstance->setField("stackTrace", trace.text(throwLocation));
        }

        throw errors::UserException(exceptionValue, typeName, throwLocation);
    }

    void rethrowUserValue(const VirtualMachine& vm, const value::Value& exceptionValue)
    {
        auto place = FrameTrace::thrownAt(exceptionValue);
        if (!place)
        {
            place = FrameTrace(vm).place();
        }
        // Without an exception class in the program the value is no object
        // (throwAwaitRejection).
        const std::string typeName =
            value::isObject(exceptionValue) ? value::asObject(exceptionValue)->getTypeName() : "RuntimeException";
        throw errors::UserException(exceptionValue, typeName, place.value_or(errors::SourceLocation()));
    }
}
