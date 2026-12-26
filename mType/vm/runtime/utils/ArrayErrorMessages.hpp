#pragma once
#include <cstdint>
#include <string>
#include "../../../value/ValueShim.hpp"
#include "../../bytecode/BytecodeProgram.hpp"

namespace vm::runtime::utils
{
    /**
     * The messages of what an access to an array raises besides a null
     * (NullAccessMessages) and an index out of bounds. Both tiers take the
     * text from here.
     */
    class ArrayErrorMessages
    {
    public:
        // ClassCastException: the receiver of the array instruction, typed
        // Object or by a type parameter, holds something else.
        static std::string notAnArray(const bytecode::BytecodeProgram::Instruction& instr, const value::Value& receiver);

        // ClassCastException: so does the source of a for-each.
        static std::string notIterable(const value::Value& source);

        // IllegalArgumentException.
        static std::string negativeSize(int64_t size, bool isDimension);

        // UnsupportedOperationException: the rows of `new int[2][3]` are parts
        // of one block, so none can be replaced.
        static std::string rowStore();
    };
}
