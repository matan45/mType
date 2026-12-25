#include "VirtualMachine.hpp"
#include <cstddef>
#include <sstream>
#include "../profiler/ProfilerHookHelper.hpp"
#include "../../debugger/DebugHookHelper.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/SourceLocation.hpp"
#include "../../gc/GC.hpp"
#include "../../value/ObjectInstance.hpp"

namespace vm::runtime
{
    namespace
    {
        // MYT-757: a call from native or compiled code, as the executors
        // report theirs. Its return is reported, so without this the debugger
        // takes the caller, at last the script itself, off its stack.
        // `ip` is the place of the call in `caller`, where there is one.
        void reportEntry(const bytecode::BytecodeProgram& callee, bytecode::FunctionNameHandle function,
                         const bytecode::BytecodeProgram* caller, size_t ip, bool debugging)
        {
            const std::string& name = callee.getFrameName(function);
            profiler::ProfilerHookHelper::onFunctionEntry(name);
            if (!debugging) return;
            const auto* location = caller ? caller->getSourceLocation(ip) : nullptr;
            const auto* metadata = location ? nullptr : callee.getFunctionMeta(function);
            if (metadata) location = callee.getSourceLocation(metadata->startOffset);
            debugger::DebugHookHelper::enterFunctionHook(
                name, location ? errors::SourceLocation(location->filename, location->line, location->column)
                               : errors::SourceLocation());
        }
    }

    void VirtualMachine::pushCallFrame(CallFrame frame)
    {
        if (callStack.size() >= maxCallStackSize)
        {
            // MYT-228: clear any stale pending bindings so a future call
            // can't pick them up after the exception is caught. Mirrors
            // the same guard in ExecutionContext::pushCallFrame.
            if (executionCtx)
            {
                executionCtx->pendingTypeArgs.reset();
            }

            throw errors::RuntimeException(stackOverflowMessage(frame));
        }

        // MYT-228: same consume-and-clear convention as
        // ExecutionContext::pushCallFrame so this VM-level entry stays in sync.
        // Hot path: pendingTypeArgs is null, single branch.
        if (executionCtx && executionCtx->pendingTypeArgs)
        {
            executionCtx->adoptPendingTypeArgs(frame);  // MYT-630: positional arguments renamed
        }

        callStack.push_back(std::move(frame));

        if (debuggingEnabled || profiler::ProfilerHookHelper::isProfilingEnabled())
        {
            reportEntry(*programForFrame(callStack.back()), callStack.back().functionName,
                        executionCtx ? executionCtx->program : nullptr, instructionPointer, debuggingEnabled);
        }
    }

    std::string VirtualMachine::stackOverflowMessage(const CallFrame& overflowing) const
    {
        std::ostringstream oss;
        oss << "Stack overflow: Maximum call stack depth of "
            << maxCallStackSize << " exceeded.\n";
        oss << "This may indicate infinite recursion.\n";
        oss << "Call stack trace (most recent call first):\n";

        auto describe = [&](const CallFrame& f) {
            const bytecode::BytecodeProgram* p =
                (f.programIndex < loadedPrograms.size()) ? loadedPrograms[f.programIndex] : program;
            oss << p->getFrameName(f.functionName);
            if (!f.definingClassName.empty())
            {
                oss << " (in class " << f.definingClassName << ")";
            }
        };
        const size_t startIdx = callStack.size() > 10 ? callStack.size() - 10 : 0;
        for (size_t i = startIdx; i < callStack.size(); ++i)
        {
            oss << "  [" << i << "] ";
            describe(callStack[i]);
            oss << "\n";
        }
        oss << "  [" << callStack.size() << "] ";
        describe(overflowing);
        oss << " <- stack overflow here\n";
        return oss.str();
    }

    void VirtualMachine::popCallStack()
    {
        if (!callStack.empty())
        {
            // The return of a compiled function; an interpreted one reports its own.
            if (debuggingEnabled || profiler::ProfilerHookHelper::isProfilingEnabled())
            {
                const std::string& name = frameName(callStack.back());
                profiler::ProfilerHookHelper::onFunctionExit(name);
                debugger::DebugHookHelper::exitFunctionHook(name);
            }

            // MYT-208: release stack-promoted allocations before pop.
            callStack.back().releaseStackObjects();
            callStack.pop_back();
        }
    }

    std::vector<std::string> VirtualMachine::getStackTrace() const
    {
        std::vector<std::string> trace;
        for (const auto& frame : callStack)
        {
            const bytecode::BytecodeProgram* p =
                (frame.programIndex < loadedPrograms.size())
                    ? loadedPrograms[frame.programIndex]
                    : program;
            std::ostringstream oss;
            oss << p->getFrameName(frame.functionName)
                << " at offset " << frame.returnAddress;
            trace.push_back(oss.str());
        }
        return trace;
    }

    void VirtualMachine::reset()
    {
        stackManager->clear();
        // MYT-208: release every frame's stack-promoted allocations before
        // clearing callStack — otherwise the pool leaks recyclable slots
        // every time reset() is invoked (e.g. uncaught-exception cleanup).
        for (auto& frame : callStack)
        {
            frame.releaseStackObjects();
        }
        callStack.clear();
        // Async calls that wait would resume in programs that are gone.
        savedState.reset();
        savedCallStacks.abandonAll();
        instructionPointer = 0;
        stats = ExecutionStats{};

        // MYT-A4: drop all JIT-side state that points at script-defined
        // ClassDefinitions. ScriptInterpreter::resetForRebuild — the sole
        // caller — also runs Environment::resetForRebuild → clearScriptDefinitions
        // which frees those ClassDefinitions. IC entries (InlineCacheTable),
        // cached compiled stubs (JitCodeCache), and feedback counters
        // (JitProfiler) all hold raw pointers into that lifetime. Without
        // this clear, the next compile-and-run with the same VM dispatches
        // through stale stubs and dereferences freed CDs (use-after-free).
        // MYT-719: and the OSR loops, whose native code goes with the cache. The
        // program is gone too, and the libraries were released before.
        loadedPrograms.clear();
        program = nullptr;
        if (executionCtx) executionCtx->program = nullptr;
        mainProgramId = 0;
        dropCompiledState();

        // MYT-370 (rebuild regression): these sets dedup static initializers
        // within a single build (MYT-325: same class in main bytecode + a
        // sidecar .mtcLib). They hold stale BytecodeProgram* and synthetic
        // "<Class>::<static_init>$static" names from the program being torn
        // down. resetForRebuild — the sole caller — frees that program and its
        // ClassDefinitions, then recompiles fresh ones whose static int fields
        // default to 0. Without clearing here, runStaticInitializers() skips
        // the re-run (name already seen) and constants like Mouse::RIGHT
        // silently read 0.
        staticInitializedPrograms.clear();
        executedStaticInitializers.clear();

        // MYT-549: the rebuild frees the programs and definitions resolved
        // call targets point into; a target resolved before is stale now.
        bumpProgramTag();
    }

    static void addRoots(std::vector<void*>& roots, const std::vector<value::Value>& values)
    {
        for (const auto& val : values)
        {
            if (void* ptr = gc::extractPointer(val))
            {
                roots.push_back(ptr);
            }
        }
    }

    static void addRoots(std::vector<void*>& roots, const CallFrame& frame)
    {
        if (frame.thisInstance)
        {
            roots.push_back(frame.thisInstance.get());
        }

        // MYT-208: stack-promoted `this` (NEW_STACK ctor) and frame-owned
        // raw allocations. These are not GC-registered, but their fields
        // may hold heap references that the cycle detector must keep alive
        // while the owning frame is live. Inline array iteration over
        // [0, stackObjectsCount) — entries beyond count are uninitialised.
        if (frame.thisInstanceRaw)
        {
            roots.push_back(frame.thisInstanceRaw);
        }
        for (size_t i = 0; i < frame.stackObjectsCount; ++i)
        {
            if (frame.stackObjects[i])
            {
                roots.push_back(frame.stackObjects[i]);
            }
        }

        if (frame.sharedFrame)
        {
            addRoots(roots, frame.sharedFrame->locals);
        }

        if (frame.originatingLambda)
        {
            roots.push_back(frame.originatingLambda.get());
        }
    }

    std::vector<void*> VirtualMachine::collectGCRoots() const
    {
        std::vector<void*> roots;
        const auto addExecution = [&roots](const std::vector<value::Value>& values, const std::vector<CallFrame>& frames)
        {
            addRoots(roots, values);
            for (const auto& frame : frames)
            {
                addRoots(roots, frame);
            }
        };
        addExecution(stackManager->getStack(), callStack);
        for (const auto& parked : parkedStacks)
        {
            addExecution(*parked.values, *parked.frames);
        }
        return roots;
    }
}
