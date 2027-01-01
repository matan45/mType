#pragma once
#include <vector>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <unordered_map>
#include <algorithm>
#include <span>
#include <unordered_set>
#include "../bytecode/BytecodeProgram.hpp"
#include "../../value/ValueType.hpp"
#include "../../environment/Environment.hpp"
#include "../../gc/GCConfig.hpp"
#include "../../runtime/LoopBudget.hpp"
#include "context/ExecutionContext.hpp"
#include "context/NativeCallbacks.hpp"
#include "context/WaitingCalls.hpp"
#include "stack/StackManager.hpp"
#include "utils/FunctionOwner.hpp"
#include "utils/NativeStack.hpp"
#include "utils/ResolvedCallTarget.hpp"

// Forward declarations for JIT
namespace vm::jit {
    struct JitContext;
    class JitProfiler;
    class JitCodeCache;
    class JitCompiler;
    class OSRManager;
    struct JitActivation;
}

// Forward declarations for inline caching
namespace vm::jit::ic {
    class InlineCacheTable;
    class TypeFeedbackCollector;
}

// Forward declarations of executors
namespace vm::runtime {
    class StackOperationsExecutor;
    class ComparisonExecutor;
    class LogicalExecutor;
    class ArithmeticExecutor;
    class BitwiseExecutor;
    class ControlFlowExecutor;
    class VariableExecutor;
    class FunctionExecutor;
    class TypeExecutor;
    class ArrayExecutor;
    class ObjectExecutor;
    class LambdaExecutor;
    class ExceptionExecutor;
    class PrimitiveMethodExecutor;  // Phase 3
    class InlineCacheExecutor;      // Phase 6
}

// Forward declarations of utility helpers
namespace vm::runtime::utils {
    class ExceptionHandler;
}

// Forward declaration for event loop
namespace runtime {
    class EventLoop;
}

// Forward declaration for exceptions
namespace errors {
    class UserException;
}

namespace value {
    struct PromiseOutcome;
    struct PromiseRejection;
}

// MYT-549: resolved call targets
namespace runtimeTypes::klass {
    class ClassDefinition;
    class ConstructorDefinition;
    class MethodDefinition;
}

namespace vm::runtime
{
    class AsyncContinuation;

    /**
     * Stack-based virtual machine for executing bytecode
     * Provides high-performance execution of compiled mType programs
     * Coordinates specialized instruction executors following SOLID principles
     */
    class VirtualMachine : public std::enable_shared_from_this<VirtualMachine>
    {
    private:
        // Program data
        const bytecode::BytecodeProgram* program;

        // MYT-197: pre-warmed handle for the "__script_main__" sentinel. Set
        // in execute() at program bind time so the top-of-interpret check
        // `callStack.back().functionName == scriptMainHandle` is an integer
        // compare instead of a hashmap-probe per pop.
        bytecode::FunctionNameHandle scriptMainHandle{ bytecode::INVALID_FN_HANDLE };

        // Multi-program support: loaded library programs (index 0 = main)
        std::vector<const bytecode::BytecodeProgram*> loadedPrograms;
        std::unordered_set<const bytecode::BytecodeProgram*> staticInitializedPrograms;
        // MYT-325: per-name dedup so the same `<ClassName>::<static_init>$static`
        // doesn't run twice when a class lives in both the embedded main
        // bytecode and a sidecar .mtcLib (or any other multi-program scenario).
        std::unordered_set<std::string> executedStaticInitializers;

        // Execution state
        std::shared_ptr<StackManager> stackManager;
        std::vector<CallFrame> callStack;
        size_t maxCallStackSize;  // Maximum allowed call stack depth
        size_t instructionPointer;

        // Environment integration
        std::shared_ptr<environment::Environment> environment;

        // Event loop integration (for async/await support)
        std::unique_ptr<::runtime::EventLoop> eventLoop;
        std::function<void(const value::PromiseRejection&)> rejectionHandler;
        ::runtime::LoopBudget programBudget;
        class ParkedExecution;
        // The stacks of the waits in place now running the event loop.
        struct ParkedStacks
        {
            std::vector<value::Value>* values;
            std::vector<CallFrame>* frames;
            size_t awaitAt;  // the AWAIT it waits at
        };
        std::vector<ParkedStacks> parkedStacks;
        // The calls that wait at an `await` for the event loop to resume them.
        WaitingCalls waitingCalls;
        // The script's own code, once it waited; until it has ended.
        std::shared_ptr<AsyncContinuation> script;
        std::exception_ptr scriptFailure;
        WaitingPlace waitingPlaceOf(const AsyncContinuation& call) const;
        // The one resume() runs now, innermost.
        AsyncContinuation* resumed = nullptr;

        // MYT-644: throws what an `await` of a rejected promise raises, as a
        // user exception located where it was thrown, or at the AWAIT
        // (`awaitIP` in `prog`) when no code threw it. A
        // rejection that carries only a message (a native's reject(text), a
        // task that failed in C++) gets a RuntimeException instance with that
        // message: without an object no `catch` could match it.
        [[noreturn]] void throwRejection(const value::PromiseRejection& rejection,
                                         const errors::SourceLocation& location) const;
        [[noreturn]] void throwAwaitRejection(const value::PromiseRejection& rejection,
                                              const bytecode::BytecodeProgram* prog,
                                              size_t awaitIP) const;

        // Execution statistics
        ExecutionStats stats;
        std::chrono::steady_clock::time_point executionStart;

        // Debugging state
        bool debuggingEnabled;
        std::string currentSourceFile;
        int currentSourceLine;

        // No handler took `e`. When an async function runs above `floor`, the
        // innermost one returns a promise rejected with it; false otherwise.
        // An error scripts cannot catch rejects it with a RuntimeException.
        bool rejectAsyncFrame(const errors::ScriptException& e, size_t floor);

        // Execution context (persists across calls so executors don't hold dangling refs)
        std::unique_ptr<ExecutionContext> executionCtx;
        void ensureExecutors();   // when there are none yet
        void createExecutors();

        // Specialized executors
        std::unique_ptr<StackOperationsExecutor> stackOpsExecutor;
        std::unique_ptr<ComparisonExecutor> comparisonExecutor;
        std::unique_ptr<LogicalExecutor> logicalExecutor;
        std::unique_ptr<ArithmeticExecutor> arithmeticExecutor;
        std::unique_ptr<BitwiseExecutor> bitwiseExecutor;
        std::unique_ptr<ControlFlowExecutor> controlFlowExecutor;
        std::unique_ptr<VariableExecutor> variableExecutor;
        std::unique_ptr<FunctionExecutor> functionExecutor;
        std::unique_ptr<TypeExecutor> typeExecutor;
        std::unique_ptr<ArrayExecutor> arrayExecutor;
        std::unique_ptr<ObjectExecutor> objectExecutor;
        std::unique_ptr<LambdaExecutor> lambdaExecutor;
        std::unique_ptr<ExceptionExecutor> exceptionExecutor;
        std::unique_ptr<PrimitiveMethodExecutor> primitiveMethodExecutor;  // Phase 3

        // Utility helpers
        std::unique_ptr<utils::ExceptionHandler> exceptionHandler;

        // JIT compilation support
        std::unique_ptr<vm::jit::JitProfiler> jitProfiler;
        std::unique_ptr<vm::jit::JitCodeCache> jitCodeCache;
        std::unique_ptr<vm::jit::JitCompiler> jitCompiler;
        std::unique_ptr<vm::jit::OSRManager> osrManager;
        bool jitEnabled;
        size_t compiledSuspensions = 0;
        size_t jitNativeDepth = 0;  // Tracks JIT native recursion depth to prevent C++ stack overflow
        const vm::jit::JitActivation* activation = nullptr;  // see getActivation

        // Cycle-prevention flag: set while runJitMiniInterpret is draining a
        // frame on behalf of a JIT-helper fallback (callFunctionFromJit /
        // callMethodFromJit). When set, executeCallWithJit / _Fast skip JIT
        // dispatch and route directly to the interpreter's handleCall —
        // avoiding the 8-native-frame-per-iteration cycle that otherwise
        // forms when a JIT-fallback mini-interpret hits a CALL whose JIT
        // dispatch re-spawns another callFunctionFromJit (the asmjit-frame
        // sizes blow Windows' 1MB native stack before the managed callStack's
        // own 1000-frame overflow check fires). Non-recursive calls inside
        // the fallback also stay in the interpreter — minor speed loss in a
        // path that was already pessimised by the helper bailing out.
        bool inJitFallbackInterpreter = false;

        // Phase 6: Inline caching and type specialization
        std::unique_ptr<vm::jit::ic::InlineCacheTable> inlineCacheTable;
        std::unique_ptr<vm::jit::ic::TypeFeedbackCollector> typeFeedbackCollector;
        std::unique_ptr<InlineCacheExecutor> inlineCacheExecutor;
        bool icEnabled;

    public:
        explicit VirtualMachine(std::shared_ptr<environment::Environment> env,
                               size_t maxStackDepth = 0);  // 0 means use default from constants
        ~VirtualMachine(); // Must be declared in .cpp where executor types are complete

        // Execution
        value::Value execute(const bytecode::BytecodeProgram& bytecodeProgram);
        value::Value executeFunction(const std::string& functionName, const std::vector<value::Value>& args);
        void runStaticInitializers(const bytecode::BytecodeProgram& bytecodeProgram);
        void runStaticInitializersForLoadedPrograms();
        // Those of the libraries only: a script runs its own when it comes to
        // their classes, except the ones a library has run (MYT-757).
        void runStaticInitializersOfLibraries();
        bool hasRunStaticInitializer(const std::string& functionName) const
        {
            return executedStaticInitializers.count(functionName) > 0;
        }
        // Whether a static initializer of `prog` awaits a promise and what
        // runs now is another task: `prog` is not ready, and cannot get
        // ready before this returns.
        bool isInitializationWaiting(const bytecode::BytecodeProgram& prog) const;
        // Whether static initializers of `prog` are still to run or running,
        // in a load that has begun.
        bool isInitializationUnfinished(const bytecode::BytecodeProgram& prog) const;

        // C++ Interop API - Object creation and method invocation.
        // MYT-208: takes a span, which a std::vector<Value> converts to.
        // MYT-721: `constructorSignature` names the constructor the compiler
        // chose; null selects one by the argument values.
        value::Value createObject(const std::string& className, std::span<const value::Value> args,
                                  const std::string* constructorSignature = nullptr);
        // The same for compiled code: takes the values out of `args`, so that
        // the constructor ends the life of an argument it overwrites.
        value::Value createObjectFromJit(const std::string& className, std::span<value::Value> args,
                                         const std::string* constructorSignature = nullptr);

        // MYT-551: a new instance of `classDef` built by exactly `constructor`
        // (one of the class's own; null only when it declares none) with
        // `typeBindings` (T -> "Int" for a Box<Int>). Unlike createObject
        // nothing is selected by the arguments: they must be bound already
        // (reflection's InvocationBinder checks them).
        value::Value constructWith(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
                                   const std::unordered_map<std::string, std::string>& typeBindings,
                                   const runtimeTypes::klass::ConstructorDefinition* constructor,
                                   std::span<const value::Value> args);

        // MYT-208: JIT-side stack-promoted allocation. Mirrors createObjectFromJit but
        // calls ObjectInstancePool::acquireRaw, pushes the raw pointer onto
        // the current frame's stackObjects, and returns a STACK_OBJECT-tagged
        // Value. Non-trivial ctors fall back to createObjectFromJit (heap) to keep
        // the v1 implementation small — the dominant `class { int F = a }`
        // pattern hits the trivial-ctor fast path here.
        value::Value createStackObject(const std::string& className, std::span<value::Value> args,
                                       const std::string* constructorSignature = nullptr);

        struct NestedEntry;

        value::Value invokeMethod(std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                                 const std::string& methodName,
                                 std::span<const value::Value> args);
        value::Value invokeStaticMethod(const std::string& className,
                                        const std::string& methodName,
                                        std::span<const value::Value> args);
        value::Value invokeLambda(std::shared_ptr<BytecodeLambda> lambda,
                                  const std::vector<value::Value>& args);
        // Takes the values out of `args`.
        value::Value invokeLambda(std::shared_ptr<BytecodeLambda> lambda,
                                  std::span<value::Value> args);

        // ---- MYT-549: interop calls on already-resolved targets ----
        // invokeMethod / invokeStaticMethod / createObject resolve by name
        // and then run the call here. A caller that keeps a target (a
        // reflective Method, a host's method handle) calls invokeResolved
        // and skips the lookups. Resolution finds the body in whichever
        // loaded program holds it, and the call frame carries that program.
        //
        // The program tag changes whenever the VM's set of programs changes
        // (setProgram, addLoadedProgram, removeLoadedProgram, execute of
        // another program, reset); a target resolved under another tag is
        // stale and invokeResolved rejects it.
        uint64_t getProgramTag() const noexcept { return programTag; }
        bool isCurrent(const utils::ResolvedCallTarget& target) const noexcept
        {
            return target.programTag == programTag;
        }
        // The method `receiverClass` dispatches `methodName` with `argCount`
        // arguments to (an override wins). The name may carry parameter types
        // ("put/Apple"), and must where the class has several overloads with
        // that many parameters. Throws MethodNotFoundException
        // when there is none, and "has no bytecode" when it has no compiled
        // body (Object's own four methods resolve to Kind::NativeObjectMethod).
        utils::ResolvedCallTarget resolveInstanceTarget(const runtimeTypes::klass::ClassDefinition& receiverClass,
                                                        const std::string& methodName, size_t argCount);
        utils::ResolvedCallTarget resolveStaticTarget(const runtimeTypes::klass::ClassDefinition& classDef,
                                                      const std::string& methodName, size_t argCount);
        // MYT-550: exactly `method`, no dispatch (a static, private or final
        // method; a reflective Method that must not dispatch).
        // `definingClassName` is the class that declares it.
        utils::ResolvedCallTarget resolveDeclaredTarget(const runtimeTypes::klass::MethodDefinition& method,
                                                        const std::string& definingClassName);
        // MYT-550: what `receiverClass` runs for `declared` (an instance method
        // of the class, an ancestor or an interface): the override with the
        // same signature wins, as for a compiled call; `declared` itself when
        // none does. A static `declared` resolves to itself.
        utils::ResolvedCallTarget resolveOverrideTarget(const runtimeTypes::klass::ClassDefinition& receiverClass,
                                                        const runtimeTypes::klass::MethodDefinition& declared,
                                                        const std::string& declaringClassName);
        utils::ResolvedCallTarget resolveConstructorTarget(const runtimeTypes::klass::ConstructorDefinition& ctor,
                                                           const std::string& className);
        // `receiver`: the object (heap, stack-promoted or value object) for an
        // instance method, std::monostate for a static one. Same exception
        // and async behaviour as invokeMethod (MYT-111, MYT-113, MYT-643).
        value::Value invokeResolved(const utils::ResolvedCallTarget& target,
                                    const value::Value& receiver,
                                    std::span<const value::Value> args);
        // Runs the resolved constructor on `instance` (already allocated).
        value::Value constructResolved(const utils::ResolvedCallTarget& target,
                                       std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                                       std::span<const value::Value> args);

        // C++ Interop API - Field access
        value::Value getField(std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                             const std::string& fieldName);
        void setField(std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                     const std::string& fieldName,
                     const value::Value& value);
        value::Value getStaticField(const std::string& className, const std::string& fieldName);
        void setStaticField(const std::string& className, const std::string& fieldName, const value::Value& value);

        // Program management
        // (VirtualMachinePrograms.cpp). The main program is loaded program 0.
        void setProgram(const bytecode::BytecodeProgram* prog);

        // Multi-program support (library loading)
        void addLoadedProgram(const bytecode::BytecodeProgram* prog);
        // Drops what the VM compiled or cached for `prog`, and every other
        // program's links to it (MYT-719). The later programs' indices move.
        // False for the main program and for one that is not loaded.
        [[nodiscard]] bool removeLoadedProgram(const bytecode::BytecodeProgram* prog);
        // Whether a call into `prog` is on the call stack.
        bool isProgramRunning(const bytecode::BytecodeProgram* prog) const;
        // Whether an async call that waits has to return into `prog`.
        bool isProgramSuspended(const bytecode::BytecodeProgram* prog) const;
        // For a library that failed to initialize, and goes whatever waits for
        // it: an async call that has to return into it is rejected when it
        // would resume, and the natives' callbacks into it do nothing.
        void abandonCallsInto(const bytecode::BytecodeProgram& prog, const std::string& library);
        // The callbacks natives keep to call later. A native that stores a
        // script callback stores what keep() returns.
        NativeCallbacks& getNativeCallbacks() { return nativeCallbacks; }
        const NativeCallbacks& getNativeCallbacks() const { return nativeCallbacks; }
        // The index of `prog` among the loaded programs; the running frame's
        // when it is not one of them.
        size_t indexOfProgram(const bytecode::BytecodeProgram* prog) const;
        // Keeps what an unloaded library owned alive until no compiled code is
        // running: compiled code up the native stack can still name it.
        void retainUntilIdle(std::shared_ptr<const void> object);
        size_t getLoadedProgramCount() const { return loadedPrograms.size(); }
        const std::vector<const bytecode::BytecodeProgram*>& getLoadedPrograms() const {
            return loadedPrograms;
        }
        // Every program of this VM once. getLoadedPrograms() lacks the main
        // one while a script runs without setProgram and without libraries.
        std::vector<const bytecode::BytecodeProgram*> getPrograms() const;

        // MYT-197: resolve the BytecodeProgram that owns a given frame's
        // FunctionNameHandle. Use when formatting a frame that may not be
        // on the currently-executing program (stack-trace walks, exception
        // unwinding, debugger frame inspection). Falls back to the main
        // program when programIndex is out of range.
        const bytecode::BytecodeProgram* programForFrame(const CallFrame& frame) const {
            if (frame.programIndex < loadedPrograms.size()) {
                return loadedPrograms[frame.programIndex];
            }
            return program;
        }

        const std::string& frameName(const CallFrame& frame) const {
            return programForFrame(frame)->getFrameName(frame.functionName);
        }

        // MYT-636: after a saved call stack is put back, execute the program
        // its top frame is in (the main program when no frame is active).
        // The async driver restores and resumes call stacks whose top frame
        // can be in a library's program.
        void syncProgramToTopFrame() {
            if (executionCtx) {
                executionCtx->program = callStack.empty() ? program : programForFrame(callStack.back());
            }
        }

        // MYT-636: an interop loop (invokeMethod, invokeStaticMethod,
        // invokeLambda, executeFunction, the JIT's mini-interpreter, the async
        // driver) ends when its frames return. Ending because the instruction
        // pointer ran off the end of the program while frames above
        // targetDepth are still active is an engine fault: report it instead
        // of returning as if the call had completed (an exe ended silently
        // with exit code 0).
        void requireFramesUnwound(size_t targetDepth) const {
            if (callStack.size() > targetDepth) {
                reportRanPastEnd(targetDepth);
            }
        }
        [[noreturn]] void reportRanPastEnd(size_t targetDepth) const;
        std::string ranPastEndMessage(size_t targetDepth) const;

        // MYT-642: an interop entry point runs a nested interpreter loop on
        // the native stack. Called before each of them starts its loop:
        // throws the located "Stack overflow" error while there is still
        // room for it to leave (utils::nativeStack::interopHeadroom),
        // instead of the process ending with a native stack overflow. The
        // mini-interpreter (runJitMiniInterpret) makes the same check itself,
        // because its callers have pushed a frame it must pop first.
        bool nativeStackLeftForInterop() const noexcept {
            return utils::nativeStack::roomForInterop();
        }
        void requireNativeStackForInterop() const {
            if (!nativeStackLeftForInterop()) {
                reportNativeStackExhausted();
            }
        }
        [[noreturn]] void reportNativeStackExhausted() const;
        std::string nativeStackExhaustedMessage() const;

        // The instruction loop of the interop entry points (invokeMethod,
        // invokeStaticMethod, invokeLambda, createObject, executeFunction):
        // runs until the call stack is back at `targetDepth`. A user
        // exception with a handler above the boundary continues there; the
        // handler search stops at `targetDepth` (MYT-643: its unwind floor),
        // so the frames below the boundary are left as they were. True when
        // the loop ended (its frames returned or the program ended); false when a user exception escaped.
        //
        // MYT-642: one that escapes is handed back in `escaped`, not rethrown
        // from inside the catch block (utils/NativeStack.hpp). The loop is a
        // function of its own so that its catch blocks leave by returning:
        // leaving them for code after the loop, in the same function, made
        // the compiler spill the loop's registers on every instruction.
        // Other exceptions pass through untouched.
        bool runNestedLoop(size_t targetDepth, bool countInstructions,
                           std::optional<std::exception_ptr>& escaped);

        // MYT-643: what an interop entry point puts back when its call ends.
        // It keeps the call stack's depth, not a copy of the stack: the
        // exception handler never unwinds below that depth, and the frames
        // the call pushed are popped, so the caller's frames are as they
        // were. (A copy per call made nested calls cost O(depth) each and a
        // reflective recursion O(depth^2) memory.)
        struct NestedEntry
        {
            size_t ip;
            size_t depth;
            size_t stackSize;
            const bytecode::BytecodeProgram* executionProgram;
        };
        NestedEntry captureNestedEntry() const noexcept;

        // Pops the frames above entry.depth (releasing their stack objects),
        // drains the operand stack to entry.stackSize, and restores the
        // instruction pointer and the executing program.
        void restoreNestedEntry(const NestedEntry& entry);
        void popFramesTo(size_t depth) noexcept;

        // The same for the mini-interpreter (runJitMiniInterpret), which
        // handles a user exception only when the frame it started has a
        // handler in scope. False when an exception escaped: `escaped`
        // holds it.
        bool runMiniInterpretLoop(size_t savedCallStackDepth, std::optional<std::exception_ptr>& escaped);
        // runNestedLoop for a caller that lets no exception through.
        bool runNestedLoopNoThrow(size_t targetDepth, std::optional<std::exception_ptr>& escaped);

        // Event loop integration (lazy initialization)
        ::runtime::EventLoop* getEventLoop() const { return eventLoop.get(); }
        ::runtime::EventLoop* ensureEventLoop();  // Create EventLoop if it doesn't exist
        // `value` comes from a native, or is the promise of a call: when it is
        // a promise, the event loop hears of a rejection nobody handles.
        void watchRejection(const value::Value& value) { if (value::isPromise(value)) watchPromise(value); }
        // An embedder's: hears of every rejection nobody handled; the program
        // goes on then. Without one it ends the program (services/ProgramEnd).
        void setRejectionHandler(std::function<void(const value::PromiseRejection&)> handler);
        const std::function<void(const value::PromiseRejection&)>& getRejectionHandler() const { return rejectionHandler; }
        // The exception an unhandled rejection is reported as.
        [[noreturn]] void throwUnhandled(const value::PromiseRejection& rejection) const;
        // AWAIT in a compiled function, of anything but a fulfilled promise,
        // which is the last of `operands`. Puts the top call aside with what
        // the interpreter would have on its stack, and gives the promise of
        // the call. Throws the rejection of a rejected one.
        value::Value suspendCompiledCall(std::span<value::Value> locals, std::span<value::Value> operands,
                                         const bytecode::BytecodeProgram& prog, size_t awaitIP);
        size_t getCompiledSuspensions() const noexcept { return compiledSuspensions; }

        // The awaited promise of `call` has settled: runs it on, until it
        // returns, throws or waits again.
        void resume(AsyncContinuation& call, const value::PromiseOutcome& settled);
        // The call resume() runs now; null when none does.
        const AsyncContinuation* getResumed() const { return resumed; }
        // `call` waits for a promise that is gone: it can never go on.
        void noteLostWait(const AsyncContinuation& call);
        // A whole program begins: the calls that wait from here on are its own.
        void beginProgram() { waitingCalls.beginProgram(); }
        // How long a program may run on the event loop after its own code
        // (services/ProgramEnd); without limits as a default.
        void setProgramBudget(const ::runtime::LoopBudget& budget) { programBudget = budget; }
        const ::runtime::LoopBudget& getProgramBudget() const { return programBudget; }
        // The event loop has run to `status` for the program: throws what ended
        // the script's own code after it had waited, or that calls still wait.
        void finishScript(::runtime::LoopStatus status);

        // MYT-699: what the native blockOn() does. The value of `awaited`,
        // which has to be a promise; a pending one is waited for on the native
        // stack while the event loop runs everything else. Throws its
        // rejection, awaited at the call that runs, and an
        // IllegalStateException when the host does not allow it to wait or
        // when nothing is left that could settle the promise.
        value::Value blockOn(const value::Value& awaited);
        // Whether blockOn() may wait: a host that calls into scripts from its
        // frame loop turns it off. A settled promise needs no wait.
        void setBlockOnEnabled(bool enabled) { blockOnEnabled = enabled; }
        bool isBlockOnEnabled() const { return blockOnEnabled; }

        // State inspection
        const ExecutionStats& getStats() const;
        std::vector<std::string> getStackTrace() const;

        // Debugging support
        void setDebuggingEnabled(bool enabled) { debuggingEnabled = enabled; }
        bool isDebuggingEnabled() const { return debuggingEnabled; }
        std::shared_ptr<environment::Environment> getEnvironment() const { return environment; }
        // Hot-path access without the shared_ptr copy's atomic refcount (MYT-200).
        environment::Environment* environmentPtr() const { return environment.get(); }
        const std::vector<CallFrame>& getCallStack() const { return callStack; }
        // An execution that waits at an `await` while the event loop runs
        // another one.
        struct WaitingExecution
        {
            const std::vector<CallFrame>* frames;
            size_t awaitAt;
        };
        std::vector<WaitingExecution> waitingExecutions() const;
        size_t getInstructionPointer() const { return instructionPointer; }
        // MYT-228: mutable access for JIT helpers that need to consult the
        // current top frame's typeArgBindings (jit_cast_typeparam,
        // jit_instanceof_typeparam, jit_bind_type_args).
        std::vector<CallFrame>& getCallStackMutable() { return callStack; }
        // MYT-601: JIT type-parameter helpers resolve and cast through the
        // interpreter's TypeExecutor so both tiers share one implementation.
        TypeExecutor* getTypeExecutor() const { return typeExecutor.get(); }
        LambdaExecutor* getLambdaExecutor() const { return lambdaExecutor.get(); }
        // MYT-228: write to ExecutionContext::pendingTypeArgs from JIT
        // helpers. The very next pushCallFrame consumes the slot. Defined
        // out-of-line in VirtualMachine.cpp to avoid pulling
        // ExecutionContext.hpp here for the inline.
        void setPendingTypeArgs(std::unordered_map<std::string, std::string> bindings);

        // MYT-228: acquire a cleared pool-backed map for the JIT helper to
        // populate in-place — avoids the local-map-then-move dance the
        // setPendingTypeArgs path costs. Returns a reference to the
        // ExecutionContext's pending slot's map. Caller must ensure
        // ExecutionContext has been initialized.
        TypeArgMap& beginPendingTypeArgs();
        std::shared_ptr<StackManager> getStackManager() const { return stackManager; }
        const bytecode::BytecodeProgram* getProgram() const { return program; }

        // JIT compilation control
        void setJitEnabled(bool enabled);
        bool isJitEnabled() const { return jitEnabled; }
        vm::jit::JitCodeCache* getJitCodeCache() const { return jitCodeCache.get(); }
        vm::jit::JitProfiler* getJitProfiler() const { return jitProfiler.get(); }
        vm::jit::JitCompiler* getJitCompiler() const { return jitCompiler.get(); }
        vm::jit::OSRManager* getOSRManager() const { return osrManager.get(); }
        void printJitStats() const;

    private:
        // Per-category sections of printJitStats. Split out for readability;
        // each prints one labeled block.
        void printJitFunctionProfilingStats() const;
        void printJitCompilationStats() const;
        void printJitFieldIcStats() const;
        void printJitInlineDecisionStats() const;
        void printJitLoopOsrStats() const;
    public:
        vm::jit::ic::InlineCacheTable* getInlineCacheTable() const { return inlineCacheTable.get(); }
        vm::jit::ic::TypeFeedbackCollector* getTypeFeedbackCollector() const { return typeFeedbackCollector.get(); }

        // MYT-316: function-redefinition / plugin-reload invalidation. When a
        // function's body is replaced, every JIT'd caller that speculatively
        // pasted the old body inline must be evicted — there is no runtime
        // identity guard. Looks up reverse caller→callee edges in
        // JitCodeCache (registerInlineEdge populates them during emit),
        // invalidates each caller's JIT buffer, and scrubs the IC table to
        // satisfy MYT-315's cachedJit-pointer contract. No-op when no caller
        // ever inlined `callee`. Modeled on
        // BytecodeProgram::clearNativeCacheSlots — eager eviction, no
        // runtime check.
        // `callee` is a handle of `owner` (MYT-719: handles are per program).
        void invalidateInlinedFunctionCallers(const bytecode::BytecodeProgram& owner,
                                              bytecode::FunctionNameHandle callee);

        // Phase 6: Inline caching control
        void setICEnabled(bool enabled);
        bool isICEnabled() const { return icEnabled; }

        // JIT helper: run the function `owner` names, called as `funcName`,
        // in the interpreter and in its own program (MYT-719). Takes the
        // values out of `args`, as the method calls below do.
        value::Value callFunctionFromJit(const std::string& funcName,
                                         const utils::FunctionOwner& owner,
                                         std::span<value::Value> args);

    private:
        // Shared mini-interpret loop used by callFunctionFromJit and the two
        // callMethodFromJitDirect overloads. The caller is responsible for
        // pushing args/locals, pushing the call frame, and setting
        // instructionPointer to the function's startOffset. The helper
        // increments jitNativeDepth, runs instructions until the call frame
        // pops back to savedCallStackDepth, pops the return value, restores
        // IP and the program that was executing, and returns it. On
        // any exception it unwinds intermediate frames, restores stack/IP/
        // program, decrements jitNativeDepth, and rethrows the exception
        // (same type and what()) after the catch block that caught it has
        // ended (MYT-642). Before the loop it checks the native stack.
        value::Value runJitMiniInterpret(size_t savedIP,
                                          size_t savedCallStackDepth,
                                          size_t savedStackSize,
                                          const bytecode::BytecodeProgram* savedProgram);

        // Shared exception-unwind for runJitMiniInterpret: pops back to
        // savedCallStackDepth releasing stack-promoted allocations, restores
        // instruction pointer, drains the operand stack to savedStackSize,
        // and restores executionCtx->program.
        void restoreJitMiniInterpretState(size_t savedIP,
                                           size_t savedCallStackDepth,
                                           size_t savedStackSize,
                                           const bytecode::BytecodeProgram* savedProgram);

        // MYT-254 in-scope UserException dispatch path. Returns true if a
        // frame above savedCallStackDepth handles the exception, or is an
        // async function's that now returns a rejected promise (caller
        // should `continue` the loop); false if the exception must unwind
        // past the mini-interpret frame.
        bool tryDispatchInScopeJitUserException(
            errors::UserException& e,
            size_t savedCallStackDepth);

    public:


        // JIT helper: execute a method call from JIT code via interpreter (avoids re-entrant interpretLoop)
        value::Value callMethodFromJit(std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                                       const std::string& methodName,
                                       std::span<value::Value> args);

        // Value-class overload: dispatches without materialising a temp ObjectInstance.
        // The Value receiver carries either an ObjectInstance bridge or a ValueObject
        // shared_ptr; the method body's GET_FIELD / SET_FIELD / LOAD_LOCAL handlers
        // already accept value-object receivers so the only difference vs the
        // shared_ptr<ObjectInstance> overload is what gets pushed as local-0.
        value::Value callMethodFromJit(const value::Value& receiver,
                                       const std::string& methodName,
                                       std::span<value::Value> args);

        // JIT IC fast-path: skip method resolution by accepting pre-resolved metadata.
        // qualifiedName must include defining class prefix (e.g. "Shape::area"); funcMetadata
        // must point to that function's bytecode metadata. Used by jit_call_method_ic on hit.
        // MYT-182: calleeProgram, when non-null and different from the current
        // executionCtx->program, causes this call to run its mini-interpret
        // loop against the callee's program and restore on exit — required
        // for cross-program (library) dispatch.
        value::Value callMethodFromJitDirect(std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                                             const std::string& qualifiedName,
                                             const bytecode::BytecodeProgram::FunctionMetadata* funcMetadata,
                                             std::span<value::Value> args,
                                             const bytecode::BytecodeProgram* calleeProgram = nullptr);

    private:
        // The loaded program that has the bytecode of `qualifiedName`, the
        // calling frame's first.
        utils::FunctionOwner methodOwner(const std::string& qualifiedName) const;
    public:

        // Value-class overload — same protocol as the shared_ptr form, but
        // pushes the receiver Value directly as local-0. Required by the
        // unified IC-hit fast-dispatch (Stage B).
        value::Value callMethodFromJitDirect(const value::Value& receiver,
                                             const std::string& qualifiedName,
                                             const bytecode::BytecodeProgram::FunctionMetadata* funcMetadata,
                                             std::span<value::Value> args,
                                             const bytecode::BytecodeProgram* calleeProgram = nullptr);

        // MYT-208: STACK_OBJECT-receiver direct dispatch. Same body as the
        // shared_ptr overload but threads the raw ObjectInstance* through
        // frame.thisInstanceRaw and pushes the STACK_OBJECT Value (no
        // shared_ptr copy) as local-0. Caller (callMethodFromJitDirect Value
        // overload) verifies the tag before calling.
        value::Value callMethodFromJitDirectStack(const value::Value& receiverValue,
                                                  const std::string& qualifiedName,
                                                  const bytecode::BytecodeProgram::FunctionMetadata* funcMetadata,
                                                  std::span<value::Value> args,
                                                  const bytecode::BytecodeProgram* calleeProgram = nullptr);

        // JIT helper (MYT-146): allocate a multi-dimensional array. Mirrors
        // ArrayExecutor::handleNewArrayMulti's post-pop dispatch but takes
        // pre-popped dimensions so it's callable without an ExecutionContext.
        // `sourceProgram`: the program whose constant pool holds the type
        // name (the JIT function's; null: the main program).
        value::Value createMultiArrayFromJit(uint32_t typeNameIndex,
                                             const std::vector<int64_t>& dimensions,
                                             size_t totalDimensions,
                                             const bytecode::BytecodeProgram* sourceProgram = nullptr);

        // Reset VM state
        void reset();

        // GC: Collect root set for garbage collection
        std::vector<void*> collectGCRoots() const;

    private:
        // The loop of the script's own code and of every resumed call. It runs
        // the frames above `floor` until the lowest returns to an address
        // past the end of the code. `raised`: the rejection of the promise the
        // resumed call awaits, thrown at its AWAIT.
        value::Value interpretLoop(size_t floor, std::shared_ptr<const value::PromiseRejection> raised = nullptr);

        // Every instruction loop asks before each instruction. Every
        // GC_CHECK_INTERVAL'th time garbage may be collected, a request to
        // stop is thrown (RunInterrupt), and the answer is true. The loops
        // count together, so that many short calls from native code get there.
        bool passSafepoint()
        {
            if (++instructionsSinceSafepoint < gc::config::GC_CHECK_INTERVAL) return false;
            safepoint();
            return true;
        }
        void safepoint();
        size_t instructionsSinceSafepoint = 0;

        // Debug hook shared by interpretLoop and the interop invoke paths
        // (invokeMethod/invokeStaticMethod/invokeLambda/invokeConstructor).
        // isDebugActive() folds the per-VM flag with the
        // global debugger state; debugPauseIfNeeded() performs the breakpoint
        // check + waitForResume at the current instructionPointer. Defined in
        // VirtualMachineDebug.cpp so the debug-helper includes stay confined to
        // one TU. NOT used in the JIT mini-interpreter's own loop — JIT and the
        // debugger are mutually exclusive and adding work to that hot loop
        // perturbs JIT/OSR heuristics; a debugged call takes runNestedLoop
        // instead. (VK-1378)
        bool isDebugActive() const;
        void debugPauseIfNeeded();
        // MYT-757: stops at `thrown` when the debugger wants it. Before the
        // search for its handler, which takes the frames of the throw away.
        void debugStopAtException(const errors::UserException& thrown);
        // False when a loop below has shown `thrown` to the debugger already.
        bool isNewException(const errors::UserException& thrown);
        std::weak_ptr<runtimeTypes::klass::ObjectInstance> lastShownException;

        // Instruction dispatch
        void executeInstruction(const bytecode::BytecodeProgram::Instruction& instr);

        // Split-file dispatch fall-throughs. Primary executeInstruction falls
        // through to dispatchExtendedOps for object/iterator/primitive/array
        // opcodes, and from there to dispatchSpecialOps for type/lambda/
        // exception/async/debug/profile opcodes. Splitting the giant switch
        // across TUs keeps each .cpp under the 500-line cap.
        void dispatchExtendedOps(const bytecode::BytecodeProgram::Instruction& instr);
        void dispatchSpecialOps(const bytecode::BytecodeProgram::Instruction& instr);

        // Extracted dispatch helpers (reduce executeInstruction size)
        void trySpecializeArithmetic(const bytecode::BytecodeProgram::Instruction& instr,
                                     bytecode::OpCode intOpcode, bytecode::OpCode floatOpcode);
        // Bitwise-op runtime promotion. Mirrors trySpecializeArithmetic but
        // only INT is valid — bitwise on float is a type error, so there's no
        // FLOAT variant to pick. Callers pass the binary or unary INT opcode
        // to promote to after observing monomorphic-INT operands via type
        // feedback.
        void trySpecializeBitwise(const bytecode::BytecodeProgram::Instruction& instr,
                                  bytecode::OpCode intOpcode);
        void trySpecializeBitwiseUnary(const bytecode::BytecodeProgram::Instruction& instr,
                                       bytecode::OpCode intOpcode);
        // MYT-198: runtime fusion of PUSH_INT + ADD_INT into ADD_INT_CONST.
        // Called from trySpecializeArithmetic immediately after the ADD →
        // ADD_INT promotion lands. Keeps the symmetry with the _CACHED
        // fusions driven by InlineCacheExecutor::tryFuseWithPriorLoadLocal.
        void tryFuseAddIntConst();
        void executeCallWithJit(const bytecode::BytecodeProgram::Instruction& instr);
        void executeCallFastWithJit(const bytecode::BytecodeProgram::Instruction& instr);
        // MYT-601: shared body of executeCallWithJit / executeCallFastWithJit.
        // Pops the arguments, runs the compiled callee (inside a call frame
        // when BIND_TYPE_ARGS staged bindings for it, or when it belongs to
        // another program than the caller's) and pushes the result.
        class CalleeFrameScope;
        void runCompiledCallee(void (*jitCode)(jit::JitContext*),
                               size_t argCount,
                               const bytecode::BytecodeProgram* calleeProgram,
                               size_t calleeProgramIndex,
                               const std::string& frameName,
                               const std::string& qualifiedName);
        // Drops `name`'s compiled code and every cached pointer to it. The
        // code must not be running.
        void evictCompiledFunction(const bytecode::BytecodeProgram& owner, const std::string& name);
        // MYT-719: executeCallWithJit for a function of another program, once
        // handleCall has resolved this site. False: call it in the interpreter.
        bool tryCompiledLibraryCall(const bytecode::BytecodeProgram::Instruction& instr,
                                    const bytecode::BytecodeProgram& caller,
                                    const std::string& funcName);
        void executeAwait();
        std::shared_ptr<value::PromiseValue> requirePromise(const value::Value& awaited,
                                                            const bytecode::BytecodeProgram* prog,
                                                            size_t awaitIP) const;
        // Whether the top call may wait by itself: an async function's, or the
        // script's own code. A sync one can only get here in a file compiled
        // before `await` was refused there; it waits in place.
        bool canPutTopCallAside() const;
        void watchPromise(const value::Value& promise);
        // `values` are those of the top call, which waits: every object there
        // that a frame owns must live as long as it does.
        void requireOwnStackObjects(std::span<value::Value> values) const;
        void putTopCallAside(const std::shared_ptr<value::PromiseValue>& awaited);
        bool blockOnEnabled = true;
        // Runs everything else on the native stack until `promise`, which is
        // pending, has settled; false when nothing is left that could do it.
        bool runLoopUntilSettled(const std::shared_ptr<value::PromiseValue>& promise);
        // For the top call, when it waits for the first time.
        std::shared_ptr<AsyncContinuation> newWaitingCall();
        value::Value waitInPlace(const std::shared_ptr<value::PromiseValue>& promise,
                                 const bytecode::BytecodeProgram* prog, size_t awaitIP);

        // Helper methods (will be moved to utility classes)
        void checkStackUnderflow(size_t required) const;
        value::ValueType stringToValueType(const std::string& typeName);

        // Stack operation helpers (temporary until moved to StackManager)
        void push(const value::Value& value);
        value::Value pop();
        value::Value peek(size_t offset = 0) const;
        void popN(size_t count);

    public:
        // Call stack management with overflow protection (public for JIT access).
        // Takes the frame by value — CallFrame is move-only (TypeArgMapPtr
        // owns a pool slot). All call sites use `pushCallFrame(std::move(frame))`.
        void pushCallFrame(CallFrame frame);
        void popCallStack();
        // MYT-611: the stack-overflow error text for `overflowing`, the frame
        // that did not fit. Shared by pushCallFrame and the JIT's self
        // tail-call loop, whose looping function has no frame of its own.
        std::string stackOverflowMessage(const CallFrame& overflowing) const;

        // JIT native depth tracking (public for JIT helpers access)
        static constexpr size_t MAX_JIT_NATIVE_DEPTH = 256;
        size_t getJitNativeDepth() const { return jitNativeDepth; }

        // MYT-637: whether compiled code may run another native frame here:
        // fewer than MAX_JIT_NATIVE_DEPTH nested JIT frames AND enough native
        // stack left (utils::nativeStack::kJitHeadroom). The count alone let
        // a recursion of ~4 KB frames overflow a 1 MB stack at depth 250.
        // When false the call runs in the interpreter, whose calls live on
        // the VM's own call stack (no exception is thrown, so nothing has to
        // unwind through the deep native frames). Also gates the JIT compiler
        // and OSR, which need the same room.
        bool canEnterJitNatively() const noexcept
        {
            return jitNativeDepth < MAX_JIT_NATIVE_DEPTH &&
                   utils::nativeStack::remaining() >= utils::nativeStack::kJitHeadroom;
        }
        void incrementJitNativeDepth() { ++jitNativeDepth; }
        void decrementJitNativeDepth() { --jitNativeDepth; }

        // MYT-743: the compiled code entered last that still runs; null when
        // none does. Set by jit::runCompiled only.
        const vm::jit::JitActivation* getActivation() const { return activation; }
        void setActivation(const vm::jit::JitActivation* entered) { activation = entered; }

        // MYT-207: byte offset of jitNativeDepth so JIT-emitted code can
        // inline the depth-guard cmp + inc/dec without paying a cc.invoke
        // round-trip per self-recursive call. Defined out-of-line below so
        // the offsetof macro sees a complete type (MSVC's strict offsetof
        // refuses incomplete-type uses inside the class body). Read by
        // tryEmitSelfDirectCall.
        static const size_t kJitNativeDepthOffset;
        static const size_t kMaxCallStackSizeOffset;

    private:
        // ---- MYT-549 (last, so the offsets of the members above stay) ----
        // A process-wide counter's next value, so no two VMs (and no two
        // program sets of one VM) share a tag.
        static uint64_t nextProgramTag() noexcept;
        void bumpProgramTag() noexcept { programTag = nextProgramTag(); }
        uint64_t programTag = nextProgramTag();

        // ---- MYT-719 (VirtualMachinePrograms.cpp) ----
        // The id of the last main program; by id, because the previous one may
        // be destroyed already. 0: none.
        uint32_t mainProgramId = 0;
        // Called when `prog` becomes the main program: drops the compiled
        // state when it replaces another one.
        void enterMainProgram(const bytecode::BytecodeProgram* prog);
        // The main program's calls that wait: another program takes its place,
        // or it starts from the beginning.
        void abandonCallsOfMain();
        // Forgets all compiled code, profiles and inline caches, and the
        // loaded libraries' links to other programs. The programs left compile
        // again when they are hot. Compiled code can embed another program's
        // functions and classes, so this is not limited to one program's.
        void dropCompiledState();
        // So that a library loaded again initializes its classes again.
        void forgetStaticInitializers(const bytecode::BytecodeProgram& prog);

        // ---- VirtualMachineStaticInit.cpp ----
        // The id of the last program execute() ran (see scriptInitializes).
        uint32_t scriptProgramId = 0;
        bool scriptInitializes(const bytecode::BytecodeProgram& bytecodeProgram,
                               const std::string& initializerName) const;
        void runStaticInitializer(const bytecode::BytecodeProgram& bytecodeProgram,
                                  const std::string& initializerName);
        // Runs the frame above `depth`; false: the exception is in `escaped`.
        bool runInitializerFrame(size_t depth, std::optional<std::exception_ptr>& escaped);
        // The first loaded library whose static initializers have not begun,
        // in load order; null when there is none.
        const bytecode::BytecodeProgram* nextUninitializedLibrary() const;
        // The programs whose static initializers run now, innermost last.
        struct RunningInitializer
        {
            const bytecode::BytecodeProgram* program;
            std::string name;
            size_t parkedBelow;  // the waits in place when it began
        };
        class RunningScope;
        std::vector<RunningInitializer> runningInitializers;
        // Throws when this initializer waits below another task.
        void requireNotWaiting(const std::string& initializerName) const;
        void releaseRetiredState();
        std::vector<std::shared_ptr<const void>> retained;
        NativeCallbacks nativeCallbacks;

        // Pushes the receiver (when there is one), the arguments and the
        // callee's remaining local slots, then the call frame (with the
        // callee's program index), and switches execution to the callee's
        // program at its first instruction. Returns the frame base.
        // Moves the arguments when their type is not const.
        template <typename Argument>
        size_t enterResolvedFrame(const utils::ResolvedCallTarget& target,
                                  const value::Value* receiver,
                                  std::span<Argument> args);
        // Runs the frame enterResolvedFrame pushed until it returns, then puts
        // the entry state back. The body of every interop entry point.
        value::Value runInteropFrame(const NestedEntry& entry, size_t frameBase,
                                     std::optional<std::exception_ptr>& escaped);
        // enterResolvedFrame + runInteropFrame for a method, or the native
        // Object method a Kind::NativeObjectMethod target names.
        value::Value runResolvedMethod(const NestedEntry& entry,
                                       const utils::ResolvedCallTarget& target,
                                       const value::Value* receiver,
                                       std::span<const value::Value> args,
                                       std::optional<std::exception_ptr>& escaped);
        // The same for a constructor run on `instance`.
        void runResolvedConstructor(const NestedEntry& entry,
                                    const utils::ResolvedCallTarget& target,
                                    const value::Value& instance,
                                    std::span<value::Value> args,
                                    std::optional<std::exception_ptr>& escaped);
        // MYT-551: createObject's and constructWith's shared half: a new
        // instance of `classDef` with `typeBindings` (the native store
        // attached), then `constructor` run on it (none: the class declares
        // no constructor). `className` names the class in frames.
        value::Value constructNew(const NestedEntry& entry,
                                  const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
                                  const std::string& className,
                                  const std::unordered_map<std::string, std::string>& typeBindings,
                                  const runtimeTypes::klass::ConstructorDefinition* constructor,
                                  std::span<value::Value> args,
                                  std::optional<std::exception_ptr>& escaped);
    };

    // MYT-207: out-of-line definition. `inline` lets the same constant live
    // in every TU that includes this header without ODR conflicts. Must be
    // outside the class body so the type is complete for offsetof, and must
    // be inside vm::runtime:: so jitNativeDepth (private) is reachable
    // through the VirtualMachine:: qualified name.
    // These offsets are part of the JIT ABI: generated code reads/writes
    // the fields directly through the VM pointer. VirtualMachine is not a
    // standard-layout type, so Clang warns on offsetof even though this is
    // the intended compiler-supported extension here.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
    inline const size_t VirtualMachine::kJitNativeDepthOffset =
        offsetof(VirtualMachine, jitNativeDepth);
    inline const size_t VirtualMachine::kMaxCallStackSizeOffset =
        offsetof(VirtualMachine, maxCallStackSize);
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
}
