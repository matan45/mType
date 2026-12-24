#include "JitHelpers.hpp"
#include <optional>
#include <sstream>
#include <string>
#include "../../errors/RuntimeException.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/StringValue.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"
#include "../runtime/utils/CheckedArithmetic.hpp"
#include "../runtime/utils/GenericArithmetic.hpp"
#include "../runtime/utils/ValueConcat.hpp"
#include "../runtime/VmToStringInvoker.hpp"

namespace vm::jit
{
    // MYT-609: a generic ADD/SUB/MUL/DIV/MOD in compiled code: the numbers by
    // the interpreter's own core (GenericArithmetic), errors as the pending
    // exception (kJitFault), never thrown through JIT frames.
    static int64_t performGenericBinop(value::Value* result,
                                       const value::Value* left,
                                       const value::Value* right,
                                       vm::runtime::utils::GenericArithmetic::Op op,
                                       JitContext* ctx, uint64_t ip)
    {
        using GenericArithmetic = vm::runtime::utils::GenericArithmetic;
        std::string error;
        switch (GenericArithmetic::apply(op, *left, *right, *result, error))
        {
            case GenericArithmetic::Outcome::Done:
                return kJitOk;
            case GenericArithmetic::Outcome::Error:
                return jit_raise_runtime_message(ctx, ip, error);
            case GenericArithmetic::Outcome::NotNumbers:
                break;
        }
        // MYT-611: string concatenation, decided and formatted by the rule the
        // interpreter uses (utils::ValueConcat) on the operands as they are.
        // MYT-612: a declared toString() runs through the VM; a script
        // exception it throws becomes the pending exception.
        if (op == GenericArithmetic::Op::Add && vm::runtime::utils::ValueConcat::concatenates(*left, *right))
        {
            try
            {
                std::optional<vm::runtime::VmToStringInvoker> invoker;
                if (ctx->vm) invoker.emplace(*ctx->vm);
                const auto* calls = invoker ? &*invoker : nullptr;
                *result = value::stringValue(
                    vm::runtime::utils::ValueConcat::toString(*left, calls) +
                    vm::runtime::utils::ValueConcat::toString(*right, calls));
                return kJitOk;
            }
            catch (...)
            {
                ctx->pendingException = std::current_exception();
                return kJitFault;
            }
        }
        return jit_raise_runtime_message(ctx, ip, "Invalid binary operation");
    }

    int64_t jit_generic_add(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Add, ctx, ip);
    }

    int64_t jit_generic_sub(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Sub, ctx, ip);
    }

    int64_t jit_generic_mul(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Mul, ctx, ip);
    }

    int64_t jit_generic_div(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Div, ctx, ip);
    }

    int64_t jit_generic_mod(value::Value* result, const value::Value* left, const value::Value* right,
                            JitContext* ctx, uint64_t ip)
    {
        return performGenericBinop(result, left, right, vm::runtime::utils::GenericArithmetic::Op::Mod, ctx, ip);
    }

    int64_t jit_string_build(value::Value* operands, uint64_t count, JitContext* ctx)
    {
        try
        {
            std::optional<vm::runtime::VmToStringInvoker> invoker;
            if (ctx->vm) invoker.emplace(*ctx->vm);
            value::Value text = vm::runtime::utils::ValueConcat::join({operands, count}, invoker ? &*invoker : nullptr);
            for (uint64_t i = 1; i < count; ++i) operands[i] = value::Value{};
            operands[0] = std::move(text);
            return kJitOk;
        }
        catch (...)
        {
            ctx->pendingException = std::current_exception();
            return kJitFault;
        }
    }

    int64_t jit_generic_unary(value::Value* slot, int64_t op, JitContext* ctx, uint64_t ip)
    {
        using GenericArithmetic = vm::runtime::utils::GenericArithmetic;
        const auto unaryOp = static_cast<GenericArithmetic::UnaryOp>(op);
        value::Value result;
        if (!GenericArithmetic::applyUnary(unaryOp, *slot, result))
        {
            return jit_raise_runtime_message(ctx, ip, GenericArithmetic::unaryErrorMessage(unaryOp));
        }
        *slot = std::move(result);
        return kJitOk;
    }
}
