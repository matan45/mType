#include "JitHelpers.hpp"
#include <cstdint>
#include <exception>
#include <string>
#include "../../value/ValueShim.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../bytecode/OpCode.hpp"
#include "../runtime/utils/GenericArithmetic.hpp"
#include "../runtime/utils/PrimitiveUnbox.hpp"
#include "../runtime/utils/NullCheckUtils.hpp"
#include "../runtime/utils/ErrorLocationHelper.hpp"
#include "../runtime/VirtualMachine.hpp"

// MYT-609: the unboxes compiled code does for a boxed operand, exactly as the
// interpreter does them. Errors are stored on ctx->pendingException for the
// emitter's status exit, never thrown through JIT frames.
namespace vm::jit
{
    namespace
    {
        using GenericArithmetic = vm::runtime::utils::GenericArithmetic;

        // The generic op an interpreter typed handler (ADD_INT, MUL_FLOAT, ...)
        // falls back to when an operand is not of its type.
        GenericArithmetic::Op genericOpAt(const JitContext* ctx, uint64_t ip)
        {
            using OpCode = vm::bytecode::OpCode;
            if (!ctx->program || ip >= ctx->program->getInstructions().size())
            {
                return GenericArithmetic::Op::Add;
            }
            switch (ctx->program->getInstructions()[static_cast<size_t>(ip)].opcode)
            {
            case OpCode::SUB_INT: case OpCode::SUB_FLOAT: return GenericArithmetic::Op::Sub;
            case OpCode::MUL_INT: case OpCode::MUL_FLOAT: return GenericArithmetic::Op::Mul;
            case OpCode::DIV_INT: case OpCode::DIV_FLOAT: return GenericArithmetic::Op::Div;
            default: return GenericArithmetic::Op::Add;
            }
        }

        // The error of the interpreter's generic op when the operand is not
        // of the typed op's type: an int meeting a float, else invalid.
        int64_t raiseMismatch(JitContext* ctx, uint64_t ip, const value::Value& operand)
        {
            if (value::isInt(operand) || value::isFloat(operand))
            {
                return jit_raise_runtime_message(ctx, ip,
                    GenericArithmetic::mixedOperandsMessage(genericOpAt(ctx, ip)));
            }
            return jit_raise_runtime_message(ctx, ip, "Invalid binary operation");
        }

        template <typename Unbox>
        int64_t storeInvokeUnbox(JitContext* ctx, const Unbox& unbox)
        {
            try
            {
                unbox();
                return kJitOk;
            }
            catch (...)
            {
                if (!ctx->pendingException)
                {
                    ctx->pendingException = std::current_exception();
                }
                return kJitFault;
            }
        }
    }

    int64_t jit_arith_unbox_int(const value::Value* val, int64_t* out, JitContext* ctx,
                                uint64_t ip, uint64_t isLeft)
    {
        value::Value unboxed;
        std::string error;
        if (!GenericArithmetic::unbox(*val, unboxed, error, isLeft ? "left" : "right"))
        {
            return jit_raise_runtime_message(ctx, ip, error);
        }
        if (!value::isInt(unboxed))
        {
            return raiseMismatch(ctx, ip, unboxed);
        }
        *out = value::asInt(unboxed);
        return kJitOk;
    }

    int64_t jit_arith_unbox_float(const value::Value* val, double* out, JitContext* ctx,
                                  uint64_t ip, uint64_t isLeft)
    {
        value::Value unboxed;
        std::string error;
        if (!GenericArithmetic::unbox(*val, unboxed, error, isLeft ? "left" : "right"))
        {
            return jit_raise_runtime_message(ctx, ip, error);
        }
        if (!value::isFloat(unboxed))
        {
            return raiseMismatch(ctx, ip, unboxed);
        }
        *out = value::asFloat(unboxed);
        return kJitOk;
    }

    int64_t jit_raise_null_intrinsic_operand(JitContext* ctx, uint64_t ip, uint64_t isReceiver)
    {
        return storeInvokeUnbox(ctx, [&] {
            const auto intrinsic = ctx->program->getInstructions()[static_cast<size_t>(ip)].opcode;
            vm::runtime::utils::ErrorLocationHelper::throwUserExceptionAt(
                ctx->program, static_cast<size_t>(ip), ctx->vm ? ctx->vm->getEnvironment() : nullptr,
                "NullPointerException",
                vm::runtime::utils::PrimitiveUnbox::nullOperandMessage(intrinsic, isReceiver != 0));
        });
    }

    int64_t jit_invoke_unbox_int(const value::Value* val, int64_t* out, JitContext* ctx,
                                 uint64_t ip, uint64_t isReceiver)
    {
        if (vm::runtime::utils::isNullValue(*val))
        {
            return jit_raise_null_intrinsic_operand(ctx, ip, isReceiver);
        }
        return storeInvokeUnbox(ctx, [&] { *out = vm::runtime::utils::PrimitiveUnbox::toInt(*val); });
    }

    int64_t jit_invoke_unbox_float(const value::Value* val, double* out, JitContext* ctx,
                                   uint64_t ip, uint64_t isReceiver)
    {
        if (vm::runtime::utils::isNullValue(*val))
        {
            return jit_raise_null_intrinsic_operand(ctx, ip, isReceiver);
        }
        return storeInvokeUnbox(ctx, [&] { *out = vm::runtime::utils::PrimitiveUnbox::toFloat(*val); });
    }
}
