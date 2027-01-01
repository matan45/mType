#pragma once
#include <memory>
#include <cstddef>
#include <vector>
#include <array>
#include <cassert>
#include <chrono>
#include <string>
#include <unordered_map>
#include <utility>
#include <iostream>
#include "TypeArgMapPtr.hpp"
#include "../../../value/ValueType.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../stack/StackManager.hpp"

namespace vm::runtime
{

    /**
     * Shared stack frame for late-bound variable access in lambdas
     * This allows multiple lambdas to share and access the same local variable space
     * Supports parent frame references for nested closures
     */
    struct SharedStackFrame {
        std::vector<value::Value> locals;  // Local variables in this frame
        std::unordered_map<std::string, size_t> nameToSlot;  // Map variable names to slots
        std::shared_ptr<SharedStackFrame> parentFrame;  // Parent frame for nested closures

        value::Value getLocal(size_t slot) const {
            if (slot < locals.size()) {
                return locals[slot];
            }
            return std::monostate{};  // sentinel for slot not found
        }

        value::Value getLocalByName(const std::string& name) const {
            // First check this frame
            auto it = nameToSlot.find(name);
            if (it != nameToSlot.end()) {
                return getLocal(it->second);
            }
            // If not found, check parent frame
            if (parentFrame) {
                return parentFrame->getLocalByName(name);
            }
            return std::monostate{};  // sentinel for not found
        }

        // A variable a lambda captures. The frame outlives the call that made
        // it, so it never holds a stack object, whose pointer ends with that
        // call: EscapeAnalysisPass keeps every object a lambda names on the
        // heap, and the assert backs that.
        void setLocal(size_t slot, const value::Value& value) {
            assert(!value::isStackObject(value) &&
                   "SharedStackFrame::setLocal: STACK_OBJECT captured by lambda — "
                   "EscapeAnalysisPass should have demoted this allocation");
            if (slot >= locals.size()) {
                locals.resize(slot + 1, std::monostate{});  // sentinel for uninitialized slots
            }
            locals[slot] = value;
        }

        void setLocal(const std::string& name, size_t slot, const value::Value& value) {
            nameToSlot[name] = slot;
            setLocal(slot, value);
        }

        // The function's own store to any of its locals, once it has a shared
        // frame. What lies above every variable a lambda names stays on the
        // operand stack alone, mostly the lambda itself: it has the frame, and
        // in the frame it would keep itself alive. No lambda names a variable
        // that holds a stack object, so its slot stays empty here and the
        // function reads its operand stack.
        void mirrorLocal(size_t slot, const value::Value& value) {
            if (slot >= locals.size()) return;
            if (value::isStackObject(value)) {
                setLocal(slot, std::monostate{});
                return;
            }
            setLocal(slot, value);
        }

        void setLocalByName(const std::string& name, const value::Value& value) {
            // First check this frame
            auto it = nameToSlot.find(name);
            if (it != nameToSlot.end()) {
                setLocal(it->second, value);
                return;
            }
            // If not found in this frame, check parent frame
            if (parentFrame) {
                parentFrame->setLocalByName(name, value);
            }
        }
    };

    // A variable of `frame` holds a lambda now, which may hold the frame.
    void noteLambdaIn(const std::shared_ptr<SharedStackFrame>& frame);

    /**
     * Bytecode lambda representation with closure support
     * Uses reference capture - captured variables are accessed from shared frame at invocation time
     */
    struct BytecodeLambda {
        size_t instructionPointer;  // Where the lambda code starts
        size_t parameterCount;      // Number of parameters
        std::shared_ptr<SharedStackFrame> capturedFrame;  // Shared frame containing captured variables
        std::vector<size_t> capturedSlots;  // Slot indices in the shared frame to capture
        std::shared_ptr<runtimeTypes::klass::ObjectInstance> capturedThis;  // Captured 'this' from method context
        std::string creatingClassName;  // Class context where lambda was created (for access checks)
        std::vector<std::string> parameterNames;  // Names of lambda parameters (for debugging)
        std::vector<std::string> capturedNames;  // Names of captured variables (for debugging)
        // MYT-197: interned handle into the owning program's frame-name table.
        // Set once at lambda creation (LambdaExecutor LAMBDA handler) and
        // copied as 4 bytes per invocation instead of per-invocation
        // std::string copy.
        vm::bytecode::FunctionNameHandle functionName{ vm::bytecode::INVALID_FN_HANDLE };
        // MYT-636: the program the lambda's code is in (a lambda written in a
        // .mtcLib runs in the library's program, wherever it is called from).
        // definingProgramIndex is its index in the VM's loaded programs when
        // the lambda was created: a hint, because unloading a library shifts
        // the indices after it (utils::resolveLambdaProgram checks it).
        const vm::bytecode::BytecodeProgram* definingProgram = nullptr;
        size_t definingProgramIndex = 0;
        // Its id, which no other program gets: a library loaded later can be
        // at an unloaded one's address. 0 when definingProgram is null.
        uint32_t definingProgramId = 0;
        // MYT-612: captures taken by value when the lambda was created: a
        // variable declared in a loop around it, which is a new variable on
        // every iteration and is not assigned once the lambda exists.
        // byValue[i] marks capture i and snapshot[i] holds its value; both are
        // empty when every capture is by reference.
        std::vector<uint8_t> byValue;
        std::vector<value::Value> snapshot;
        // MYT-622: the frame that holds capture i when it is not capturedFrame.
        // A variable the creating lambda had itself captured by reference
        // still lives in the frame of the function that declared it, and
        // capturedSlots[i] is its slot there. Empty when every capture lives
        // in capturedFrame; a null entry means capturedFrame.
        std::vector<std::shared_ptr<SharedStackFrame>> captureOwners;

        // The type arguments of the generic function or method that made the
        // lambda: its body names them after that call has returned. Shared by
        // the lambdas it makes itself; null when the creator binds none.
        std::shared_ptr<const TypeArgMap> typeArgBindings;

        // MYT-744: the interface the lambda was made for, as the source has it
        // (utils::LambdaInterface reads it); null when an Object was asked for.
        std::shared_ptr<const std::string> interfaceType;

        bool isCapturedByValue(size_t i) const { return i < byValue.size() && byValue[i] != 0; }

        // The shared frame that holds capture i (null when there is none).
        SharedStackFrame* ownerOf(size_t i) const
        {
            if (i < captureOwners.size() && captureOwners[i])
            {
                return captureOwners[i].get();
            }
            return capturedFrame.get();
        }

        // The current value of capture i: its snapshot, or its slot in the
        // frame that holds it (monostate when there is none).
        value::Value capturedValue(size_t i) const
        {
            if (isCapturedByValue(i))
            {
                return snapshot[i];
            }
            const SharedStackFrame* owner = ownerOf(i);
            if (owner && i < capturedSlots.size())
            {
                return owner->getLocal(capturedSlots[i]);
            }
            return std::monostate{};
        }

        // Capture i in place, for a reader that must not copy it: null when
        // the capture has no value yet.
        const value::Value* capturedSlot(size_t i) const
        {
            if (isCapturedByValue(i))
            {
                return &snapshot[i];
            }
            const SharedStackFrame* owner = ownerOf(i);
            if (!owner || i >= capturedSlots.size() || capturedSlots[i] >= owner->locals.size())
            {
                return nullptr;
            }
            const value::Value& held = owner->locals[capturedSlots[i]];
            return value::isVoid(held) ? nullptr : &held;
        }

        // Stores to capture i: its snapshot, or its slot in the frame that
        // holds it, where the declaring function and every other lambda that
        // captured the variable read it. False when the capture has no frame.
        bool storeCaptured(size_t i, const value::Value& newValue)
        {
            if (isCapturedByValue(i))
            {
                snapshot[i] = newValue;
                return true;
            }
            SharedStackFrame* owner = ownerOf(i);
            if (!owner || i >= capturedSlots.size())
            {
                return false;
            }
            owner->setLocal(capturedSlots[i], newValue);
            if (value::isLambda(newValue)) noteLambdaIn(owner == capturedFrame.get() ? capturedFrame : captureOwners[i]);
            return true;
        }
    };

    /**
     * The variables a call shares with its lambdas, as the call holds them.
     * When the call lets them go and a lambda still has them, they may be all
     * that keeps each other alive: the collector is told, however the call
     * ends.
     */
    class SharedFrameOwner {
    public:
        SharedFrameOwner() = default;
        SharedFrameOwner(std::shared_ptr<SharedStackFrame> owned) noexcept : frame(std::move(owned)) {}
        SharedFrameOwner(SharedFrameOwner&& other) noexcept = default;
        SharedFrameOwner& operator=(SharedFrameOwner&& other) noexcept {
            std::swap(frame, other.frame);
            other.reset();
            return *this;
        }
        ~SharedFrameOwner() { reset(); }

        void reset() noexcept {
            if (frame && frame.use_count() > 1) noteLeft();
            frame.reset();
        }

        explicit operator bool() const noexcept { return frame != nullptr; }
        SharedStackFrame* operator->() const noexcept { return frame.get(); }
        const std::shared_ptr<SharedStackFrame>& shared() const noexcept { return frame; }

    private:
        void noteLeft() const noexcept;

        std::shared_ptr<SharedStackFrame> frame;
    };

    /**
     * Call frame for function invocation
     */
    struct CallFrame {
        size_t returnAddress;                    // Where to return after function completes
        size_t frameBase;                        // Base pointer in operand stack
        size_t localBase;                        // Base of local variables
        // MYT-197: interned handle into the owning program's frame-name table.
        // Resolve via program->getFrameName(handle) for formatting; use
        // program->getFunctionMeta(handle) for O(1) metadata lookup.
        vm::bytecode::FunctionNameHandle functionName{ vm::bytecode::INVALID_FN_HANDLE };
        std::shared_ptr<runtimeTypes::klass::ObjectInstance> thisInstance;  // For method calls
        // MYT-208: stack-promoted `this` for ctor frames opened by NEW_STACK.
        // When set, `thisInstance` is null and reads must go through
        // getThisInstanceRaw(). Lifetime is owned by the *caller* frame's
        // stackObjects array — this field is a borrow.
        runtimeTypes::klass::ObjectInstance* thisInstanceRaw = nullptr;
        // MYT-208: raw ObjectInstance* allocations promoted via NEW_STACK.
        // Released back to ObjectInstancePool at frame teardown (normal return
        // OR exception unwind). Inline storage so a hot-loop pattern like
        // `function f() { Point p = new Point(...); ... }` called 2M times
        // doesn't pay 2M heap alloc/free pairs from std::vector growth on
        // every CallFrame. Capacity matches STACK_OBJECTS_PER_FRAME_CAP in
        // handleNewStack / createStackObject — once full, the runtime falls
        // back to the heap allocation path.
        static constexpr size_t kStackObjectsCap = 32;
        std::array<runtimeTypes::klass::ObjectInstance*, kStackObjectsCap> stackObjects{};
        size_t stackObjectsCount = 0;
        // Per-block / per-iteration scope stack: STACK_SCOPE_ENTER pushes the
        // current stackObjectsCount, STACK_SCOPE_LEAVE releases the slice
        // (saved..count) back to the pool and restores count. Keeps the
        // 32-slot cap from saturating in hot top-level loops where the
        // frame itself spans the whole script. 8 nesting levels is enough
        // for realistic code; deeper nests opt out of emission at compile
        // time so behavior reverts to the cap-then-heap fallback path.
        // MYT-754: compiled and inlined callees open theirs in their caller's
        // frame. Past the cap such a scope is only counted, and what is made
        // in it is released with the next scope around it that has a place.
        static constexpr size_t kStackObjectScopeStackCap = 8;
        std::array<uint16_t, kStackObjectScopeStackCap> stackObjectScopeStack{};
        uint16_t stackObjectScopeDepth = 0;
        // The event loop runs this call on after an `await`: the frame below
        // is not its caller. See AsyncContinuation.
        bool isResumed = false;
        std::shared_ptr<BytecodeLambda> originatingLambda;  // If this frame is for a lambda, reference to it (for debugging)
        std::string definingClassName;           // Class that defines the method (for access control in inheritance)
        SharedFrameOwner sharedFrame;            // Shared frame for closure capture (if this function creates lambdas)
        size_t programIndex = 0;                 // Which program in loadedPrograms this frame belongs to
        // MYT-228: method/free-function generic type-parameter bindings staged
        // by BIND_TYPE_ARGS and consumed by pushCallFrame. Empty (raw ptr
        // null) on every non-generic call — costs 8 bytes per frame and
        // zero allocation. The map itself comes from a thread-local pool
        // (TypeArgMapPtr / TypeArgMapPool), so per-call alloc is only paid
        // until the pool warms up. Resolved values are concrete type names
        // (forwarding from the caller's frame is resolved at consume time,
        // so a lookup never leaves the running frame).
        TypeArgMapPtr typeArgBindings;

        // MYT-208: prefer raw `this` when set (NEW_STACK ctor), otherwise the
        // shared_ptr's underlying pointer. Both null is legal (static frames).
        runtimeTypes::klass::ObjectInstance* getThisInstanceRaw() const noexcept {
            return thisInstanceRaw ? thisInstanceRaw : thisInstance.get();
        }

        // MYT-208: release every entry in stackObjects back to the pool and
        // reset count. Idempotent — safe to call twice (e.g. exception
        // unwind raced with normal return). Defined out-of-line in
        // ExecutionContext.cpp because the implementation needs the
        // ObjectInstancePool full type.
        void releaseStackObjects() noexcept;

        void enterStackObjectScope() noexcept {
            if (stackObjectScopeDepth < kStackObjectScopeStackCap)
                stackObjectScopeStack[stackObjectScopeDepth] = static_cast<uint16_t>(stackObjectsCount);
            ++stackObjectScopeDepth;
        }
        void leaveStackObjectScope() noexcept {
            if (stackObjectScopeDepth > 0) unwindStackObjectScopes(stackObjectScopeDepth - 1u);
        }

        // Closes the scopes above `depth`, and releases what was made in them.
        // An exception leaves them without their STACK_SCOPE_LEAVE.
        void unwindStackObjectScopes(size_t depth) noexcept;

        // MYT-208: append a raw pointer; returns false if the inline array is
        // full (caller must fall back to heap allocation). Always-inline so
        // the hot-loop NEW_STACK path emits as a tight bounds-check + store.
        bool tryPushStackObject(runtimeTypes::klass::ObjectInstance* obj) noexcept {
            if (stackObjectsCount >= kStackObjectsCap) return false;
            stackObjects[stackObjectsCount++] = obj;
            return true;
        }
    };

    /**
     * Execution statistics for profiling
     */
    struct ExecutionStats {
        size_t instructionsExecuted = 0;
        size_t functionCalls = 0;
        size_t memoryAllocated = 0;
        std::chrono::microseconds executionTime{0};
    };

    /**
     * Shared execution context passed to all instruction executors
     * Provides access to VM state and shared resources
     */
    class ExecutionContext
    {
    public:
        // Program data
        const bytecode::BytecodeProgram* program;

        // Execution state
        size_t& instructionPointer;
        std::vector<CallFrame>& callStack;
        size_t maxCallStackSize;  // Maximum allowed call stack depth

        // Stack manager
        std::shared_ptr<StackManager> stackManager;

        // Execution statistics
        ExecutionStats& stats;
        std::chrono::steady_clock::time_point& executionStart;

        // Debugging state
        bool& debuggingEnabled;
        std::string& currentSourceFile;
        int& currentSourceLine;

        // MYT-228: scratch slot for type-argument bindings staged by
        // BIND_TYPE_ARGS. The very next pushCallFrame transfers this
        // into CallFrame::typeArgBindings and clears it. Backed by the
        // same thread-local pool so the map storage is recycled.
        TypeArgMapPtr pendingTypeArgs;

        // MYT-630: the VM's loaded programs (set by VirtualMachine::
        // ensureExecutors), so a frame's FunctionMetadata can be found in the
        // program its programIndex names when the frame is pushed.
        const std::vector<const bytecode::BytecodeProgram*>* loadedPrograms = nullptr;

        ExecutionContext(
            const bytecode::BytecodeProgram* prog,
            size_t& ip,
            std::vector<CallFrame>& cs,
            size_t maxStackDepth,
            std::shared_ptr<StackManager> sm,
            ExecutionStats& st,
            std::chrono::steady_clock::time_point& exStart,
            bool& debugEnabled,
            std::string& srcFile,
            int& srcLine)
            : program(prog)
            , instructionPointer(ip)
            , callStack(cs)
            , maxCallStackSize(maxStackDepth)
            , stackManager(std::move(sm))
            , stats(st)
            , executionStart(exStart)
            , debuggingEnabled(debugEnabled)
            , currentSourceFile(srcFile)
            , currentSourceLine(srcLine)
        {}

        // Call stack management with overflow protection.
        // Takes the frame by value — CallFrame is move-only because
        // TypeArgMapPtr owns a thread-local pool slot (MYT-228). All
        // call sites use `pushCallFrame(std::move(frame))`.
        void pushCallFrame(CallFrame frame);

        // MYT-228 / MYT-630: hand the staged type arguments to the frame
        // about to be pushed, renaming arguments staged by position to the
        // called function's own type parameter names. Call only when
        // pendingTypeArgs is set (the hot path never gets here).
        void adoptPendingTypeArgs(CallFrame& frame);

        // MYT-173: obtain a mutable reference to the instruction at `offset` in
        // the current program. Runtime opcode rewriting (CALL_METHOD <->
        // CALL_METHOD_CACHED and analogous future specializations) legitimately
        // needs to mutate the `Instruction::opcode` field. `program` is typed as
        // `const BytecodeProgram*` by convention (read-mostly), but the pointee
        // is never declared `const` at the object level — every
        // `BytecodeProgram` in the VM is created as a non-const object and owned
        // non-const by the VM/loadedPrograms storage. Centralising the cast here
        // keeps that invariant documented in exactly one place; callers stay
        // agnostic.
        bytecode::BytecodeProgram::Instruction& getMutableInstructionAt(size_t offset) const {
            return const_cast<bytecode::BytecodeProgram*>(program)
                ->getMutableInstruction(offset);
        }

        // MYT-201: sparse per-IP cached state (IC shape + specialisation
        // snapshots + fusion slot + observed type). Use getOrCreateCachedState
        // on write paths (promote / deopt / fuse); use findCachedState on
        // read paths (returns nullptr when no entry exists).
        bytecode::BytecodeProgram::CachedInstructionState& getOrCreateCachedState(size_t ip) const {
            return program->getOrCreateCachedState(ip);
        }
        const bytecode::BytecodeProgram::CachedInstructionState* findCachedState(size_t ip) const {
            return program->findCachedState(ip);
        }

        // MYT-622: while a lambda can reach a function's shared frame, that
        // frame holds the current value of every local it registered: a
        // lambda's store goes there only, so the operand-stack copy can be
        // stale. Once no lambda holds the shared frame (the call frame is its
        // only owner), its values are copied back to the stack and it is
        // dropped, so readers that take locals straight from the stack
        // (type-quickened loads, fused opcodes, OSR) see the current values.
        // Returns true when the top frame has no shared frame afterwards.
        // A lambda's own frame keeps its shared frame (it holds parameters).
        bool foldUnreachableSharedFrame()
        {
            if (callStack.empty())
            {
                return true;
            }
            CallFrame& frame = callStack.back();
            if (!frame.sharedFrame)
            {
                return !frame.originatingLambda;
            }
            if (frame.originatingLambda || frame.sharedFrame.shared().use_count() > 1)
            {
                return false;
            }
            const auto& locals = frame.sharedFrame->locals;
            for (size_t slot = 0; slot < locals.size(); ++slot)
            {
                const size_t stackPos = frame.localBase + slot;
                if (!value::isVoid(locals[slot]) && stackPos < stackManager->size())
                {
                    (*stackManager)[stackPos] = locals[slot];
                }
            }
            frame.sharedFrame.reset();
            return true;
        }

        // The current value of the top frame's local `slot`, in place: for an
        // opcode that reads a local without the copy LOAD_LOCAL makes
        // (ARRAY_LENGTH_LOCAL, the fused LOAD_LOCAL + call/field opcodes).
        // Same order as LOAD_LOCAL: a lambda's capture, then the shared frame
        // while lambdas hold it, then the operand stack.
        const value::Value& peekLocal(size_t slot)
        {
            if (callStack.empty())
            {
                return (*stackManager)[slot];
            }
            CallFrame& frame = callStack.back();
            if (frame.sharedFrame && !foldUnreachableSharedFrame())
            {
                const BytecodeLambda* lambda = frame.originatingLambda.get();
                if (lambda && slot >= lambda->parameterCount &&
                    slot - lambda->parameterCount < lambda->capturedSlots.size())
                {
                    if (const value::Value* captured = lambda->capturedSlot(slot - lambda->parameterCount))
                    {
                        return *captured;
                    }
                }
                const auto& locals = frame.sharedFrame->locals;
                if (slot < locals.size() && !value::isVoid(locals[slot]))
                {
                    return locals[slot];
                }
            }
            return (*stackManager)[frame.localBase + slot];
        }

    };
}
