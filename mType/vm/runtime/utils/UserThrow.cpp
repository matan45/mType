#include "UserThrow.hpp"

#include <sstream>
#include <string>

#include "ErrorLocationHelper.hpp"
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

        // "  at <file>:<line>:<col>" for the throw site, then one line per
        // call frame, innermost caller first.
        std::string buildStackTrace(const VirtualMachine& vm,
                                    const bytecode::BytecodeProgram* program,
                                    const bytecode::BytecodeProgram::SourceLocation* throwLoc)
        {
            std::ostringstream stackTrace;
            if (throwLoc)
            {
                stackTrace << "  at " << throwLoc->filename << ":"
                           << throwLoc->line << ":" << throwLoc->column << "\n";
            }
            else
            {
                stackTrace << "  at <unknown location>\n";
            }

            const auto& callStack = vm.getCallStack();
            for (auto it = callStack.rbegin(); it != callStack.rend(); ++it)
            {
                const auto& frame = *it;
                // The returnAddress points to the instruction AFTER the call.
                size_t callSite = frame.returnAddress > 0 ? frame.returnAddress - 1 : frame.returnAddress;
                // MYT-197: resolve handle via the frame's own program.
                const std::string& frameNameStr = vm.frameName(frame);
                const auto* loc = program ? program->getSourceLocation(callSite) : nullptr;
                if (loc)
                {
                    stackTrace << "  at " << frameNameStr << " ("
                               << loc->filename << ":" << loc->line << ":"
                               << loc->column << ")\n";
                }
                else
                {
                    stackTrace << "  at " << frameNameStr
                               << " (bytecode offset " << frame.returnAddress << ")\n";
                }
            }
            return stackTrace.str();
        }
    }

    void throwUserValue(const VirtualMachine& vm,
                        const bytecode::BytecodeProgram* program,
                        std::size_t instructionPointer,
                        const value::Value& exceptionValue)
    {
        const auto* currentLoc = program ? program->getSourceLocation(instructionPointer) : nullptr;
        errors::SourceLocation throwLocation;
        if (currentLoc)
        {
            throwLocation = errors::SourceLocation(currentLoc->filename, currentLoc->line, currentLoc->column);
        }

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
            objInstance->setField("stackTrace", buildStackTrace(vm, program, currentLoc));
        }

        throw errors::UserException(exceptionValue, typeName, throwLocation);
    }
}
