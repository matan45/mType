#include "VirtualMachine.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <optional>
#include <utility>
#include <sstream>
// All executor headers needed for unique_ptr<Executor> default destructor.
#include "executors/ArithmeticExecutor.hpp"
#include "executors/ArrayExecutor.hpp"
#include "executors/BitwiseExecutor.hpp"
#include "executors/ComparisonExecutor.hpp"
#include "executors/ControlFlowExecutor.hpp"
#include "executors/ExceptionExecutor.hpp"
#include "executors/FunctionExecutor.hpp"
#include "executors/InlineCacheExecutor.hpp"
#include "executors/LambdaExecutor.hpp"
#include "executors/LogicalExecutor.hpp"
#include "executors/ObjectExecutor.hpp"
#include "executors/PrimitiveMethodExecutor.hpp"
#include "executors/StackOperationsExecutor.hpp"
#include "executors/TypeExecutor.hpp"
#include "executors/VariableExecutor.hpp"
#include "RuntimeFlags.hpp"
#include "utils/ExceptionHandler.hpp"
#include "utils/FrameTrace.hpp"
#include "utils/HostFunction.hpp"
#include "../../constants/ExecutionMode.hpp"
#include "../../errors/FunctionNotFoundException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/ScriptException.hpp"
#include "../../errors/UserException.hpp"
#include "../../gc/GC.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../jit/JitCodeCache.hpp"
#include "../jit/JitIteratorSlotCache.hpp"
#include "../jit/JitCompiler.hpp"
#include "../jit/JitProfiler.hpp"
#include "../jit/OSRManager.hpp"
#include "../jit/ic/InlineCacheTable.hpp"
#include "../jit/ic/TypeFeedbackCollector.hpp"

namespace vm::runtime
{
    VirtualMachine::VirtualMachine(std::shared_ptr<environment::Environment> env,
                                   size_t maxStackDepth)
        : program(nullptr)
          , stackManager(std::make_shared<StackManager>())
          , maxCallStackSize(maxStackDepth == 0 ? constants::vm::DEFAULT_MAX_CALL_STACK_SIZE : maxStackDepth)
          , instructionPointer(0)
          , environment(std::move(env))
          , eventLoop(nullptr)
          , debuggingEnabled(false)
          , currentSourceFile("")
          , currentSourceLine(0)
          , jitEnabled(false)
          , icEnabled(false)
    {
        callStack.reserve(256);

        if (!gc::GC::isInitialized())
        {
            gc::GC::initialize();
        }

        // Wire up root collector so GC can scan VM stack and call frames.
        if (auto* coordinator = gc::GC::get())
        {
            coordinator->addRootCollector(this, [this]() { return collectGCRoots(); });
        }

        // Executors are initialized in execute() once a program is bound,
        // because ExecutionContext requires a valid program pointer.
    }

    VirtualMachine::~VirtualMachine()
    {
        // MYT-613: the collector captures `this`; it stayed registered after
        // the VM was gone.
        if (auto* coordinator = gc::GC::get())
        {
            coordinator->removeRootCollector(this);
        }
        // One that waits may hold the promise it waits for.
        waitingCalls.abandonAll();
        // The cache is keyed by class definitions this VM's programs may own.
        jit::clearIteratorSlotCache();
    }

    void VirtualMachine::setPendingTypeArgs(std::unordered_map<std::string, std::string> bindings)
    {
        // MYT-228: stage type-arg bindings into the ExecutionContext scratch
        // slot. The next pushCallFrame consumes them into the new frame.
        // Pulls a map from the pool and moves the caller's bindings into it
        // so the storage is recycled across generic calls.
        if (!executionCtx) return;
        auto& target = executionCtx->pendingTypeArgs.acquireFresh();
        target = std::move(bindings);
    }

    TypeArgMap& VirtualMachine::beginPendingTypeArgs()
    {
        // MYT-228: caller-populated pool map. acquireFresh clears any prior
        // pending map and returns a reference for in-place insertion.
        return executionCtx->pendingTypeArgs.acquireFresh();
    }

    void VirtualMachine::setJitEnabled(bool enabled)
    {
        jitEnabled = enabled;
        if (enabled && !jitProfiler)
        {
            jitProfiler  = std::make_unique<jit::JitProfiler>();
            jitCodeCache = std::make_unique<jit::JitCodeCache>();
            jitCompiler  = std::make_unique<jit::JitCompiler>();
            osrManager   = std::make_unique<jit::OSRManager>();
            if (RuntimeFlags::jitThreshold > 0) jitProfiler->setHotThreshold(RuntimeFlags::jitThreshold);
            if (RuntimeFlags::osrThreshold > 0) osrManager->getLoopProfiler().setOsrThreshold(RuntimeFlags::osrThreshold);
        }
        if (enabled) setICEnabled(true);
    }

    void VirtualMachine::setICEnabled(bool enabled)
    {
        icEnabled = enabled;
        if (enabled && !inlineCacheTable)
        {
            inlineCacheTable = std::make_unique<jit::ic::InlineCacheTable>();
            typeFeedbackCollector = std::make_unique<jit::ic::TypeFeedbackCollector>(*inlineCacheTable);
        }
    }

    value::Value VirtualMachine::execute(const bytecode::BytecodeProgram& bytecodeProgram)
    {
        if (program != &bytecodeProgram)
        {
            bumpProgramTag();  // MYT-549: resolved call targets name programs
        }
        program = &bytecodeProgram;
        bytecodeProgram.markTakenByVm();  // MYT-645
        enterMainProgram(program);
        scriptProgramId = program->id();

        // Below a blockOn() that waits, the loops of its caller still hold the
        // executors.
        if (parkedStacks.empty()) createExecutors();
        executionCtx->program = program;
        abandonCallsOfMain();
        {
            instructionPointer = program->getEntryPoint();
            executionStart = std::chrono::steady_clock::now();
            stats = ExecutionStats{};

            // Create an initial call frame for the implicit "main" function
            // so global scope variables can be captured by lambdas.
            // MYT-197: pre-warm the sentinel handle once at bind time —
            // subsequent equality checks in the hot interpretation path are
            // integer compares.
            scriptMainHandle = program->internFrameName("__script_main__");
            CallFrame mainFrame;
            mainFrame.returnAddress = program->getInstructionCount();
            mainFrame.frameBase = 0;
            mainFrame.localBase = 0;
            mainFrame.functionName = scriptMainHandle;
            mainFrame.thisInstance = nullptr;
            mainFrame.definingClassName = "";
            callStack.push_back(std::move(mainFrame));
            // MYT-631: the script frame's local slots exist from the start, as
            // a function frame's do (FunctionExecutor pushes localCount of
            // them). They used to appear as each declaration ran, so a slot
            // the compiler takes in the middle of an expression sat on top of
            // an operand that was still needed.
            while (stackManager->size() < program->getTopLevelLocalCount())
            {
                stackManager->push(value::Value(std::monostate{}));
            }
        }

        try
        {
            value::Value result = interpretLoop(callStack.size() - 1);

            if (script) return result;  // it waits; the event loop runs it on

            // MYT-197: integer compare against the pre-warmed sentinel.
            // MYT-208: release stack-promoted allocations before pop.
            if (!callStack.empty() && callStack.back().functionName == scriptMainHandle) {
                callStack.back().releaseStackObjects();
                callStack.pop_back();
            }

            return result;
        }
        catch (...)
        {
            if (parkedStacks.empty())
            {
                reset();
            }
            else
            {
                // A caller of blockOn() that waits below still uses the rest.
                popFramesTo(0);
                stackManager->clear();
            }
            throw;
        }
    }

    value::Value VirtualMachine::executeFunction(const std::string& functionName, const std::vector<value::Value>& args)
    {
        // MYT-643: what to put back when the call ends (see NestedEntry).
        const NestedEntry entry = captureNestedEntry();

        // MYT-642: an exception leaves through `escaped`, rethrown after the
        // catch blocks (never inside one: see utils/NativeStack.hpp). An
        // optional, so a call that throws nothing constructs nothing.
        std::optional<std::exception_ptr> escaped;
        try
        {
            if (!program)
            {
                throw errors::RuntimeException("No program loaded");
            }
            requireNativeStackForInterop();  // MYT-642

            // MYT-754: a native has no code here.
            const auto* funcMetadata = utils::HostFunction::find(*program, functionName, args.size());
            if (!funcMetadata)
            {
                // MYT-46: typed throw → MT-E1010 NameFunctionNotFound.
                throw errors::FunctionNotFoundException(functionName);
            }

            ensureExecutors();

            if (executionCtx)
            {
                executionCtx->program = program;
            }

            size_t frameBase = stackManager->size();
            for (const auto& arg : args)
            {
                push(arg);
            }
            for (size_t i = args.size(); i < funcMetadata->localCount; ++i)
            {
                push(std::monostate{});
            }

            CallFrame frame;
            frame.returnAddress = entry.ip;
            frame.frameBase = frameBase;
            frame.localBase = frameBase;
            frame.functionName = program->internFrameName(functionName);
            frame.thisInstance = nullptr;
            frame.programIndex = 0;

            pushCallFrame(std::move(frame));
            stats.functionCalls++;
            instructionPointer = funcMetadata->startOffset;

            value::Value result = std::monostate{};
            // MYT-643: the frame returns to entry.ip, the caller's own
            // instruction. The handler search stops at the boundary, so a
            // try around the native call in the caller is found by the
            // caller's loop, not here (it used to be found here, and the
            // exception returned as this call's result).
            if (!runNestedLoop(entry.depth, /*countInstructions=*/true, escaped))
            {
                std::rethrow_exception(std::move(*escaped));  // to the handlers below
            }

            requireFramesUnwound(entry.depth);  // MYT-636
            if (stackManager->size() > frameBase)
            {
                result = stackManager->pop();
            }

            restoreNestedEntry(entry);
            return result;
        }
        catch (errors::UserException& e)
        {
            // MYT-643: the handler stopped at the boundary, so the frames
            // below it (the caller's) are still on the stack: decorating
            // would replace the trace the throw recorded with theirs.
            if (entry.depth == 0) utils::FrameTrace::reportUncaught(e);
            escaped.emplace(std::current_exception());
        }
        catch (errors::ScriptException& e)
        {
            // MYT-46: decorate using the LIVE callStack BEFORE restoring the
            // saved one — the live stack still contains any frame pushed by
            // interpretLoop. The decorator no-ops on empty stacks.
            utils::FrameTrace(*this).describe(e);
            escaped.emplace(std::current_exception());
        }
        catch (...)
        {
            escaped.emplace(std::current_exception());
        }
        restoreNestedEntry(entry);
        std::rethrow_exception(std::move(*escaped));
    }

    void VirtualMachine::push(const value::Value& value)
    {
        stackManager->push(value);
    }

    value::Value VirtualMachine::pop()
    {
        return stackManager->pop();
    }

    value::Value VirtualMachine::peek(size_t offset) const
    {
        return stackManager->peek(offset);
    }

    void VirtualMachine::popN(size_t count)
    {
        stackManager->popN(count);
    }

    const ExecutionStats& VirtualMachine::getStats() const
    {
        return stats;
    }

    std::string VirtualMachine::ranPastEndMessage(size_t targetDepth) const
    {
        const bytecode::BytecodeProgram* current = executionCtx ? executionCtx->program : program;
        size_t index = 0;
        while (index < loadedPrograms.size() && loadedPrograms[index] != current)
        {
            ++index;
        }
        std::ostringstream oss;
        oss << "Internal error: '" << (callStack.empty() ? std::string("<script>") : frameName(callStack.back()))
            << "' ran past the end of program " << index << " (instruction " << instructionPointer << " of "
            << (current ? current->getInstructionCount() : 0) << ") with "
            << (callStack.size() > targetDepth ? callStack.size() - targetDepth : 0)
            << " call frame(s) still active";
        return oss.str();
    }

    void VirtualMachine::reportRanPastEnd(size_t targetDepth) const
    {
        throw errors::RuntimeException(ranPastEndMessage(targetDepth));
    }

    void VirtualMachine::reportNativeStackExhausted() const
    {
        throw errors::RuntimeException(nativeStackExhaustedMessage());
    }

    std::string VirtualMachine::nativeStackExhaustedMessage() const
    {
        // Same shape as stackOverflowMessage, which reports the VM's own
        // frame limit; this one is reached first when every script call
        // nests a native call (reflection, a callback run by native code).
        size_t below = 0;  // the calls that wait in blockOn() further down
        for (const auto& parked : parkedStacks) below += parked.frames->size();
        std::ostringstream oss;
        oss << "Stack overflow: the native stack is exhausted by nested calls from native code "
            << "into the script (" << below + callStack.size() << " call frames deep).\n";
        oss << "This may indicate infinite recursion through reflection, a native callback or blockOn().\n";
        oss << "Call stack trace (most recent call last):\n";
        const size_t startIdx = callStack.size() > 10 ? callStack.size() - 10 : 0;
        for (size_t i = startIdx; i < callStack.size(); ++i)
        {
            oss << "  [" << below + i << "] " << frameName(callStack[i]);
            if (!callStack[i].definingClassName.empty())
            {
                oss << " (in class " << callStack[i].definingClassName << ")";
            }
            oss << "\n";
        }
        return oss.str();
    }
}
