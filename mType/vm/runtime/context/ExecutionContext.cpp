#include "ExecutionContext.hpp"
#include "../utils/TypeArgResolution.hpp"
#include <algorithm>
#include <cstddef>
#include "../../../errors/RuntimeException.hpp"
#include "../../../gc/GC.hpp"
#include "../../../value/ObjectInstancePool.hpp"
#include <sstream>

namespace vm::runtime
{
    void noteLambdaIn(const std::shared_ptr<SharedStackFrame>& frame)
    {
        gc::GC::noteCandidate(frame, gc::config::GCObjectType::SHARED_FRAME);
    }

    void SharedFrameOwner::noteLeft() const noexcept
    {
        if (std::any_of(frame->locals.begin(), frame->locals.end(), value::isLambda)) noteLambdaIn(frame);
    }

    void CallFrame::releaseStackObjects() noexcept
    {
        if (stackObjectsCount == 0)
        {
            stackObjectScopeDepth = 0;
            return;
        }
        auto& pool = value::ObjectInstancePool::getInstance();
        for (size_t i = 0; i < stackObjectsCount; ++i)
        {
            if (stackObjects[i]) pool.releaseRaw(stackObjects[i]);
        }
        stackObjectsCount = 0;
        stackObjectScopeDepth = 0;
    }

    void CallFrame::unwindStackObjectScopes(size_t depth) noexcept
    {
        if (stackObjectScopeDepth <= depth) return;
        stackObjectScopeDepth = static_cast<uint16_t>(depth);
        if (depth >= kStackObjectScopeStackCap) return;
        const size_t kept = stackObjectScopeStack[depth];
        if (stackObjectsCount <= kept) return;
        auto& pool = value::ObjectInstancePool::getInstance();
        for (; stackObjectsCount > kept; --stackObjectsCount)
        {
            if (auto* object = stackObjects[stackObjectsCount - 1]) pool.releaseRaw(object);
        }
    }


    void ExecutionContext::pushCallFrame(CallFrame frame)
    {
        // Check for stack overflow
        if (callStack.size() >= maxCallStackSize)
        {
            // MYT-228: a BIND_TYPE_ARGS may have populated pendingTypeArgs
            // immediately before this push. Releasing it here on the
            // throw path prevents stale bindings from leaking into the
            // next unrelated call once the exception is caught.
            pendingTypeArgs.reset();

            // Build a helpful error message with stack trace
            std::ostringstream oss;
            oss << "Stack overflow: Maximum call stack depth of "
                << maxCallStackSize << " exceeded.\n";
            oss << "This may indicate infinite recursion.\n";
            oss << "Call stack trace (most recent call first):\n";

            // Show last 10 frames to help identify recursion pattern.
            // Best-effort: resolve handles against the current program. Cross-
            // library frame-name fidelity is sacrificed here (this is an
            // emergency-diagnostics path; the real call-stack walks in
            // ExceptionExecutor / ControlFlowExecutor go through vm->frameName).
            size_t startIdx = callStack.size() > 10 ? callStack.size() - 10 : 0;
            for (size_t i = startIdx; i < callStack.size(); ++i)
            {
                oss << "  [" << i << "] " << program->getFrameName(callStack[i].functionName);
                if (!callStack[i].definingClassName.empty())
                {
                    oss << " (in class " << callStack[i].definingClassName << ")";
                }
                oss << "\n";
            }

            // Add the frame that would overflow
            oss << "  [" << callStack.size() << "] " << program->getFrameName(frame.functionName);
            if (!frame.definingClassName.empty())
            {
                oss << " (in class " << frame.definingClassName << ")";
            }
            oss << " <- stack overflow here\n";

            throw errors::RuntimeException(oss.str());
        }

        // MYT-228: consume the type-argument scratch slot into the
        // moved-in frame BEFORE push so the frame already owns its map
        // when it lands in the vector. Hot path: pendingTypeArgs is null,
        // single branch.
        if (pendingTypeArgs)
        {
            adoptPendingTypeArgs(frame);
        }

        callStack.push_back(std::move(frame));
    }

    void ExecutionContext::adoptPendingTypeArgs(CallFrame& frame)
    {
        TypeArgMap* staged = pendingTypeArgs.releasePtr();
        if (utils::hasPositionalTypeArgs(*staged))
        {
            // The frame's program, not `program`: a call into a library
            // switches `program` only after the push.
            const bytecode::BytecodeProgram* owner =
                (loadedPrograms && frame.programIndex < loadedPrograms->size())
                    ? (*loadedPrograms)[frame.programIndex]
                    : program;
            const auto* callee = owner ? owner->getFunctionMeta(frame.functionName) : nullptr;
            utils::bindPositionalTypeArgs(*staged, callee ? &callee->genericTypeParameters : nullptr);
        }
        frame.typeArgBindings.adopt(staged);
    }
}
