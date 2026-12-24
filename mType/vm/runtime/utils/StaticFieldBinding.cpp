#include "StaticFieldBinding.hpp"
#include "ErrorLocationHelper.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../environment/registry/ClassRegistry.hpp"
#include "../../../errors/FieldNotFoundException.hpp"
#include "../../../errors/RuntimeException.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        [[noreturn]] void fail(const bytecode::BytecodeProgram& program, size_t ip, const std::string& message)
        {
            ErrorLocationHelper::throwErrorAt<errors::RuntimeException>(&program, ip, message);
        }
    }

    StaticFieldBinding StaticFieldBinding::resolve(const environment::registry::ClassRegistry& classes,
                                                   const bytecode::BytecodeProgram& program, size_t ip)
    {
        const auto& instruction = program.getInstruction(ip);
        if (instruction.numOperands() == 0)
        {
            fail(program, ip, std::string(bytecode::getOpCodeName(instruction.opcode)) + " requires operand");
        }
        const std::string& qualifiedName = program.getConstantPool().getString(instruction.inlineOperands[0]);
        const size_t separator = qualifiedName.find("::");
        if (separator == std::string::npos)
        {
            fail(program, ip, std::string(bytecode::getOpCodeName(instruction.opcode)) +
                              " requires qualified name (ClassName::fieldName): " + qualifiedName);
        }

        const std::string className = qualifiedName.substr(0, separator);
        StaticFieldBinding found;
        found.name = qualifiedName.substr(separator + 2);
        const auto owner = classes.findClass(className);
        if (!owner)
        {
            fail(program, ip, "Class not found: " + className);
        }
        found.field.owner = owner.get();
        found.field.definition = owner->getField(found.name);
        if (!found.field)
        {
            throw errors::FieldNotFoundException(found.name, className);
        }
        if (!found.field.definition->isStatic())
        {
            fail(program, ip, "Field '" + found.name + "' is not static");
        }
        return found;
    }

    void StaticFieldBinding::requireAssignable(const bytecode::BytecodeProgram& program, size_t ip) const
    {
        if (field.definition->isFinal() && field.definition->isInitialized())
        {
            fail(program, ip, "Cannot assign to final static field '" + field.owner->getName() + "::" + name + "'");
        }
    }
}
