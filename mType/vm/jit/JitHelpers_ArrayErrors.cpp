#include "JitHelpers.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <string>
#include "../../value/ValueShim.hpp"
#include "../../value/NativeArray.hpp"
#include "../../value/FlatMultiArray.hpp"
#include "../../value/SparseMultiArray.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/UserException.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/utils/ArrayErrorMessages.hpp"
#include "../runtime/utils/AsyncRejection.hpp"
#include "../runtime/utils/ErrorLocationHelper.hpp"
#include "../runtime/utils/FrameTrace.hpp"
#include "../runtime/utils/NullAccessMessages.hpp"
#include "../runtime/utils/NullCheckUtils.hpp"
#include "../runtime/utils/UserThrow.hpp"

// MYT-608: errors raised by compiled code. Each helper builds exactly the
// exception the interpreter throws for the same instruction (class, message,
// source location) and stores it on ctx->pendingException; the emitter then
// leaves through the compile's pending-exception exit. Throwing through
// asmjit frames is not possible (no unwind data), so these used to either
// terminate the process or not be checked at all.
namespace vm::jit
{
    namespace
    {
        using vm::runtime::utils::ArrayErrorMessages;

        [[noreturn]] void throwRuntimeAt(const JitContext* ctx, uint64_t ip, const std::string& message)
        {
            const auto* loc = ctx->program ? ctx->program->getSourceLocation(static_cast<size_t>(ip)) : nullptr;
            if (loc)
            {
                throw errors::RuntimeException(message,
                    errors::SourceLocation(loc->filename, loc->line, loc->column));
            }
            throw errors::RuntimeException(message);
        }

        // `error` is the exception being handled.
        void keepDescribed(JitContext* ctx, auto& error)
        {
            if (ctx->vm) vm::runtime::utils::FrameTrace(*ctx->vm).describe(error);
            ctx->pendingException = std::current_exception();
        }

        // Not by keepPendingException: it throws a second time to see the type.
        int64_t storePending(JitContext* ctx, const auto& raise)
        {
            if (ctx->pendingException) return kJitFault;
            try
            {
                raise();
            }
            catch (errors::UserException& e)
            {
                keepDescribed(ctx, e);
            }
            catch (errors::ScriptException& e)
            {
                keepDescribed(ctx, e);
            }
            catch (...)
            {
                ctx->pendingException = std::current_exception();
            }
            return kJitFault;
        }

        // Size and the message prefix ArrayBoundsChecker uses for this array
        // kind. False when the value is not an array.
        bool describeArray(const value::Value& v, size_t& size, std::string& kind)
        {
            if (value::isNativeArray(v))
            {
                size = value::asNativeArray(v)->size();
                kind = "Array";
                return true;
            }
            if (value::isFlatMultiArray(v))
            {
                size = value::asFlatMultiArray(v)->size();
                kind = "FlatMultiArray";
                return true;
            }
            if (value::isSparseMultiArray(v))
            {
                size = value::asSparseMultiArray(v)->size();
                kind = "SparseMultiArray";
                return true;
            }
            return false;
        }

        // An exception of the script: `className` is a class of lib/exceptions.
        [[noreturn]] void throwScriptAt(const JitContext* ctx, uint64_t ip, const char* className,
                                        const std::string& message)
        {
            vm::runtime::utils::ErrorLocationHelper::throwUserExceptionAt(
                ctx->program, static_cast<size_t>(ip), ctx->vm ? ctx->vm->getEnvironment() : nullptr,
                className, message);
        }

        [[noreturn]] void throwNotAnArray(const JitContext* ctx, const value::Value& receiver, uint64_t ip)
        {
            const auto& instr = ctx->program->getInstructions()[static_cast<size_t>(ip)];
            if (vm::runtime::utils::isNullValue(receiver))
                throwScriptAt(ctx, ip, "NullPointerException",
                              vm::runtime::utils::NullAccessMessages::array(instr));
            throwScriptAt(ctx, ip, "ClassCastException", ArrayErrorMessages::notAnArray(instr, receiver));
        }

        [[noreturn]] void throwArrayError(const JitContext* ctx, const value::Value& array,
                                          int64_t index, uint64_t ip)
        {
            size_t size = 0;
            std::string kind;
            if (!describeArray(array, size, kind))
                throwNotAnArray(ctx, array, ip);

            if (index < 0 || static_cast<uint64_t>(index) >= size)
            {
                throwScriptAt(ctx, ip, "IndexOutOfBoundsException",
                              kind + " index out of bounds: " + std::to_string(index) +
                                  " for array of size " + std::to_string(size));
            }
            // An in-bounds failure is a single-index store into a multi-dim array.
            throwScriptAt(ctx, ip, "UnsupportedOperationException", ArrayErrorMessages::rowStore());
        }

        const char* runtimeErrorMessage(JitRuntimeError kind)
        {
            switch (kind)
            {
                case JitRuntimeError::DivisionByZero:    return "Division by zero";
                case JitRuntimeError::ModuloByZero:      return "Modulo by zero";
                case JitRuntimeError::IntDivideByZero:   return "Division by zero in Int.divide()";
                case JitRuntimeError::IntModuloByZero:   return "Modulo by zero in Int.modulo()";
                case JitRuntimeError::FloatDivideByZero: return "Division by zero in Float.divide()";
                case JitRuntimeError::ShiftOutOfRange:   return "Shift amount must be between 0 and 63";
            }
            return "Runtime error";
        }
    }

    void keepPendingException(JitContext* ctx)
    {
        ctx->pendingException = nullptr;
        storePending(ctx, [] { throw; });
    }

    void raisePendingException(JitContext* ctx, const std::string& message)
    {
        storePending(ctx, [&] { throw errors::RuntimeException(message); });
    }

    int64_t jit_raise_array_error(JitContext* ctx, const value::Value* array,
                                  int64_t index, uint64_t ip)
    {
        return storePending(ctx, [&] { throwArrayError(ctx, *array, index, ip); });
    }

    int64_t jit_raise_stack_overflow(JitContext* ctx, const void* funcMetadata)
    {
        return storePending(ctx, [&] {
            const auto* meta =
                static_cast<const vm::bytecode::BytecodeProgram::FunctionMetadata*>(funcMetadata);
            if (!ctx->vm || !ctx->program || !meta)
                throw errors::RuntimeException("Stack overflow: Maximum call stack depth exceeded.");
            // The tail-call loop reuses one compiled frame, which is not on
            // the VM's call stack: name it as the frame that overflowed.
            vm::runtime::CallFrame frame;
            frame.functionName = ctx->program->internFrameName(
                meta->mangledName.empty() ? meta->name : meta->mangledName);
            frame.programIndex = jitProgramIndexOf(ctx, ctx->program);
            throw errors::RuntimeException(ctx->vm->stackOverflowMessage(frame));
        });
    }

    int64_t jit_raise_runtime_error(JitContext* ctx, uint64_t ip, uint32_t kind)
    {
        return storePending(ctx, [&] {
            throwRuntimeAt(ctx, ip, runtimeErrorMessage(static_cast<JitRuntimeError>(kind)));
        });
    }

    // MYT-625: THROW in compiled code. Same validation, stackTrace and
    // UserException as the interpreter (utils::throwUserValue), stored on
    // ctx->pendingException; the caller jumps to the pending-exception exit.
    int64_t jit_throw_value(JitContext* ctx, const value::Value* exception)
    {
        return storePending(ctx, [&] { vm::runtime::utils::throwUserValue(*ctx->vm, *exception); });
    }

    int64_t jit_rethrow_value(JitContext* ctx, const value::Value* exception)
    {
        return storePending(ctx, [&] { vm::runtime::utils::rethrowUserValue(*ctx->vm, *exception); });
    }

    void jit_reject_async(JitContext* ctx)
    {
        if (!ctx->pendingException) return;
        try
        {
            std::rethrow_exception(ctx->pendingException);
        }
        catch (const errors::UserException& e)
        {
            ctx->returnValue = vm::runtime::utils::rejectedPromiseFor(e);
            ctx->vm->watchRejection(ctx->returnValue);
            ctx->hasReturnValue = true;
        }
        catch (const errors::ScriptException& e)
        {
            ctx->returnValue = vm::runtime::utils::rejectedPromiseFor(e, ctx->vm->getEnvironment());
            ctx->vm->watchRejection(ctx->returnValue);
            ctx->hasReturnValue = true;
        }
        catch (...)
        {
            return;
        }
        ctx->pendingException = nullptr;
    }

    int64_t jit_raise_runtime_message(JitContext* ctx, uint64_t ip, const std::string& message)
    {
        return storePending(ctx, [&] { throwRuntimeAt(ctx, ip, message); });
    }

    int64_t jit_raise_null_pointer(JitContext* ctx, uint64_t ip, const std::string& message)
    {
        return storePending(ctx, [&] { throwScriptAt(ctx, ip, "NullPointerException", message); });
    }

    int64_t jit_raise_unset_element(JitContext* ctx, uint64_t ip, int64_t index)
    {
        const auto& read = ctx->program->getInstructions()[static_cast<size_t>(ip)];
        return jit_raise_null_pointer(ctx, ip, vm::runtime::utils::NullAccessMessages::unsetElement(
            index, ctx->program->getConstantPool().getString(read.inlineOperands[0])));
    }

    int64_t jit_raise_class_cast(JitContext* ctx, uint64_t ip, const std::string& message)
    {
        return storePending(ctx, [&] { throwScriptAt(ctx, ip, "ClassCastException", message); });
    }

    int64_t jit_raise_negative_array_size(JitContext* ctx, int64_t size, uint64_t ip, int64_t isDimension)
    {
        return storePending(ctx, [&] {
            throwScriptAt(ctx, ip, "IllegalArgumentException",
                          ArrayErrorMessages::negativeSize(size, isDimension != 0));
        });
    }
}
