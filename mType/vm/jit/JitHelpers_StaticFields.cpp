#include "JitHelpers.hpp"
#include "JitCallerClass.hpp"
#include "JitFieldAccess.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/context/ExecutionContext.hpp"
#include "../runtime/utils/StaticFieldBindings.hpp"
#include <cstdint>
#include <exception>

namespace vm::jit
{
    using runtime::utils::StaticFieldBindings;

    namespace
    {
        // ObjectExecutor::isGlobalScope, for compiled code: only a loop of the
        // script itself runs there, in the frame it was compiled in.
        bool runsInGlobalScope(const JitContext& ctx)
        {
            if (!ctx.osrLocals || ctx.inlinedCallingClassDepth != 0 || !JitCallerClass::is(ctx, ""))
            {
                return false;
            }
            const auto& callStack = ctx.vm->getCallStack();
            return callStack.empty() ||
                   callStack.back().functionName == ctx.program->internFrameName("__script_main__");
        }
    }

    int64_t jit_get_static(value::Value* dest, JitContext* ctx, uint64_t ip)
    {
        if (ctx->pendingException) return kJitFault;
        try
        {
            const auto& target = StaticFieldBindings::at(*ctx->environment->getClassRegistryRaw(), *ctx->program, ip);
            JitFieldAccess::requireAccess(target.field, target.name, ctx, ip);
            *dest = target.field.definition->getValue();
            return kJitOk;
        }
        catch (...)
        {
            ctx->pendingException = std::current_exception();
            return kJitFault;
        }
    }

    int64_t jit_set_static(JitContext* ctx, const value::Value* newValue, uint64_t ip)
    {
        if (ctx->pendingException) return kJitFault;
        try
        {
            const auto& target = StaticFieldBindings::at(*ctx->environment->getClassRegistryRaw(), *ctx->program, ip);
            target.requireAssignable(*ctx->program, ip);
            if (!target.field.isPublic() && !runsInGlobalScope(*ctx))
            {
                JitFieldAccess::requireAccess(target.field, target.name, ctx, ip);
            }
            target.field.definition->setValue(*newValue);
            return kJitOk;
        }
        catch (...)
        {
            ctx->pendingException = std::current_exception();
            return kJitFault;
        }
    }
}
