#pragma once
#include <string>
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../bytecode/OpCode.hpp"

namespace vm::runtime::utils
{
    /**
     * The messages of the NullPointerException an access through null raises:
     * a field, an array element, a length, a for-each source. An unassigned
     * field or element is null whatever its declared type, so these reach code
     * the compiler took for null-free. Both tiers take the text from here.
     */
    class NullAccessMessages
    {
    public:
        static std::string field(const bytecode::BytecodeProgram::Instruction& instr, const std::string& fieldName,
                                 bool isSet)
        {
            if (isLoopSource(instr))
            {
                return iteration();
            }
            return std::string(isSet ? "Cannot set field '" : "Cannot access field '") + fieldName +
                   "' on null object";
        }

        // An array instruction whose array is null.
        static std::string array(const bytecode::BytecodeProgram::Instruction& instr)
        {
            if (isLoopSource(instr))
            {
                return iteration();
            }
            switch (instr.opcode)
            {
                case bytecode::OpCode::ARRAY_LENGTH:
                case bytecode::OpCode::ARRAY_LENGTH_LOCAL: return "Cannot get the length of a null array";
                case bytecode::OpCode::ARRAY_SET:          return "Cannot set an element of a null array";
                default:                                   return "Cannot access an element of a null array";
            }
        }

        // MYT-749: the read of an element that was never set.
        static std::string unsetElement(int64_t index, const std::string& elementType)
        {
            return "Element " + std::to_string(index) + " of the '" + elementType + "[]' was never set. " +
                   "Set it before it is read, or declare the array as '" + elementType + "?[]'";
        }

        // A field of such an element: `a[1].v`, `a[1].v = 2`. The type is the
        // one the array was made with.
        static std::string elementField(const bytecode::BytecodeProgram::Instruction& instr, int64_t index,
                                        const std::string& elementType, const std::string& fieldName, bool isSet)
        {
            const bool mayHoldNull = elementType.empty() || elementType.back() == '?';
            return mayHoldNull ? field(instr, fieldName, isSet) : unsetElement(index, elementType);
        }

        static std::string iteration() { return "Cannot iterate over null"; }
        static std::string iterator() { return "Cannot iterate: iterator() returned null"; }
        static std::string await() { return "Cannot await null"; }

    private:
        // The compiler lowers a for-each over an array or an ArrayList to
        // field and array instructions the script did not write.
        static bool isLoopSource(const bytecode::BytecodeProgram::Instruction& instr)
        {
            return (instr.flags & bytecode::BytecodeProgram::INSTR_FLAG_LOOP_SOURCE) != 0;
        }
    };
}
