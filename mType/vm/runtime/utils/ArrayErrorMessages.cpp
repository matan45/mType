#include "ArrayErrorMessages.hpp"
#include "LambdaInterface.hpp"
#include "../executors/TypeExecutor.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        // As a failed cast names it.
        std::string typeOf(const value::Value& value)
        {
            if (value::isAnyObject(value))
            {
                return TypeExecutor::reconstructObjectFullType(value::asObjectInstanceRaw(value));
            }
            if (value::isValueObject(value))
            {
                return TypeExecutor::reconstructValueObjectFullType(value::asValueObject(value));
            }
            if (value::isLambda(value))
            {
                const std::string type = LambdaInterface::of(*value::asLambda(value));
                return type.empty() ? "a lambda" : "a lambda for " + type;
            }
            return value::isAnyPromise(value) ? "a Promise"
                                              : ::types::TypeConversionUtils::getTypeDisplayName(value.tag());
        }

        const char* attempted(bytecode::OpCode opcode)
        {
            switch (opcode)
            {
                case bytecode::OpCode::ARRAY_LENGTH:
                case bytecode::OpCode::ARRAY_LENGTH_LOCAL: return "Cannot get the length of ";
                case bytecode::OpCode::ARRAY_SET:          return "Cannot set an element of ";
                default:                                   return "Cannot access an element of ";
            }
        }
    }

    std::string ArrayErrorMessages::notAnArray(const bytecode::BytecodeProgram::Instruction& instr,
                                               const value::Value& receiver)
    {
        return attempted(instr.opcode) + typeOf(receiver) + ": it is not an array";
    }

    std::string ArrayErrorMessages::notIterable(const value::Value& source)
    {
        return "Cannot iterate over " + typeOf(source) + ": it is neither an array nor an Iterable";
    }

    std::string ArrayErrorMessages::negativeSize(int64_t size, bool isDimension)
    {
        return std::string(isDimension ? "Array dimension size" : "Array size") + " cannot be negative: " +
               std::to_string(size);
    }

    std::string ArrayErrorMessages::rowStore()
    {
        return "Cannot replace a row of a multi-dimensional array: set its elements one by one";
    }
}
