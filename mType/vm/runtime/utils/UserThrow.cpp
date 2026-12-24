#include "UserThrow.hpp"

#include <string>

#include "ErrorLocationHelper.hpp"
#include "FrameTrace.hpp"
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

    void throwUserValue(const VirtualMachine& vm,
                        const bytecode::BytecodeProgram* program,
                        std::size_t instructionPointer,
                        const value::Value& exceptionValue)
    {
        const FrameTrace trace(vm, program, instructionPointer);
        const auto throwLocation = trace.place().value_or(errors::SourceLocation());

        // Only Exception objects (or subclasses) can be thrown.
        if (!value::isObject(exceptionValue))
        {
            ErrorLocationHelper::throwErrorAt<errors::RuntimeException>(program, instructionPointer,
                "Only classes that inherit from Exception can be thrown");
        }

        const auto& objInstance = value::asObject(exceptionValue);
        if (objInstance && !inheritsFromException(objInstance->getClassDefinition()))
        {
            ErrorLocationHelper::throwErrorAt<errors::RuntimeException>(program, instructionPointer,
                "Can only throw objects that inherit from Exception class, got: "
                + objInstance->getClassDefinition()->getName());
        }

        std::string typeName = objInstance ? objInstance->getTypeName() : "Exception";
        if (objInstance)
        {
            objInstance->setField("stackTrace", trace.text(throwLocation));
        }

        throw errors::UserException(exceptionValue, typeName, throwLocation);
    }

    void rethrowUserValue(const VirtualMachine& vm,
                          const bytecode::BytecodeProgram* program,
                          std::size_t instructionPointer,
                          const value::Value& exceptionValue)
    {
        auto place = FrameTrace::thrownAt(exceptionValue);
        if (!place)
        {
            place = FrameTrace(vm, program, instructionPointer).place();
        }
        // Without an exception class in the program the value is no object
        // (throwAwaitRejection).
        const std::string typeName =
            value::isObject(exceptionValue) ? value::asObject(exceptionValue)->getTypeName() : "RuntimeException";
        throw errors::UserException(exceptionValue, typeName, place.value_or(errors::SourceLocation()));
    }
}
