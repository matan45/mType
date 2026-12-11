#pragma once
#include <cstdint>
#include <string>
#include "../../../value/ValueType.hpp"
#include "../../bytecode/OpCode.hpp"

namespace vm::runtime::utils
{
    /**
     * MYT-609: the strict unbox of an INVOKE_INT_* / INVOKE_FLOAT_* operand (an
     * Int or Float receiver or argument): the raw int or float, or the box's
     * `value` field. Anything else, an int where a float is expected
     * included, throws. Shared by the interpreter (PrimitiveMethodExecutor)
     * and the JIT (jit_invoke_unbox_*), whose unbox promoted an int.
     */
    class PrimitiveUnbox
    {
    public:
        static int64_t toInt(const value::Value& val);
        static double toFloat(const value::Value& val);

        /**
         * MYT-616: the message of the NullPointerException an intrinsic
         * (INVOKE_INT_* / FLOAT / BOOL / STRING) raises for a null receiver or
         * argument. The receiver's message is the one a CALL_METHOD on null
         * gives. Both tiers raise it, at the call's own source location.
         */
        static std::string nullOperandMessage(bytecode::OpCode intrinsic, bool isReceiver);
    };
}
