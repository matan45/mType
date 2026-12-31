#pragma once
#include <string>
#include "JitContext.hpp"
#include <cstddef>
#include "../../value/ValueType.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include <cstdint>

namespace vm::jit
{
    namespace ic
    {
        struct FieldInlineCache;
        struct MethodInlineCache;
    }

    // GC safepoint polling counter. JIT-emitted code (JUMP_BACK back-edge,
    // self-recursive tail call) inlines the inc + threshold check and only
    // invokes jit_gc_safepoint() once per gc::config::GC_CHECK_INTERVAL
    // crossings.
    //
    // THREADING INVARIANT: plain size_t, not thread_local / not std::atomic.
    // This is load-bearing on the VM being single-threaded — async/await in
    // mType runs on the same OS thread via an event loop (see AsyncPromise
    // and VirtualMachine::driveAsyncInvocation). If the VM ever grows
    // multi-threaded (worker threads sharing a single VirtualMachine
    // instance, true parallel JIT execution, etc.), this counter MUST become
    // either:
    //   - thread_local (simplest, pays TLS access cost per JIT back-edge) or
    //   - std::atomic<size_t> with relaxed ordering (benign race on the
    //     threshold crossing is acceptable for GC polling cadence).
    // The current single-threaded assumption is what makes the plain-size_t
    // choice safe; maybeCollect() itself is internally thread-safe via its
    // own atomic flags, so a benign race on the counter only shifts polling
    // cadence — but a race on the store-back could lose an increment and
    // never trigger the threshold on a pathological schedule.
    // MYT-629: one counter for the process, by design: it only paces how
    // often compiled code asks the (process-wide) GC whether to collect.
    extern size_t g_jit_gc_poll_counter;

    // For the catch (...) of a helper: compiled code cannot be unwound, so the
    // exception waits in ctx->pendingException until it has returned. An error
    // that has no place or trace yet gets them here, while the calls inside of
    // the compiled code can still be read (MYT-743).
    void keepPendingException(JitContext* ctx);
    // The same for a RuntimeException(message) of the helper's own.
    void raisePendingException(JitContext* ctx, const std::string& message);

    // MYT-613 (JitHelpers_OSR.cpp): true when compiled code may test
    // ctx->pendingException by reading its first word.
    bool pendingExceptionReadsAsFirstWord();

    /**
     * C-linkage helper functions callable from JIT-compiled code.
     * These handle the Value variant manipulation at JIT boundaries,
     * keeping the hot path free from variant overhead.
     */
    extern "C" {
        // MYT-254: check if the JIT context has a pending exception caught
        // by a helper. Used at OSR back-edges so any silently-stored
        // exception (jit_call_method_ic and friends store exceptions on
        // ctx->pendingException because asmjit-generated frames can't unwind
        // through std::exception) bails out of the JIT loop at the next
        // iteration instead of spinning forever in no-op CALL_METHODs.
        // Returns 1 if pending, 0 otherwise. Not noexcept-attributed even
        // though it can't throw, so asmjit's invoke matches it as a
        // standard C function.
        int64_t jit_has_pending_exception(const JitContext* ctx);
        // MYT-754: see emitMissedExitCheck.
        void jit_missed_exit(const JitContext* ctx, uint64_t instruction);

        int64_t jit_unbox_int(const value::Value* val);
        void jit_set_return_int(JitContext* ctx, int64_t val);
        void jit_set_return_bool(JitContext* ctx, int64_t val);
        // MYT-683: also stops the run when RunInterrupt asks for it, through
        // ctx->pendingException.
        void jit_gc_safepoint(JitContext* ctx);

        double jit_unbox_float(const value::Value* val);
        // MYT-606: INT_TO_FLOAT on a boxed slot. Only an INT changes;
        // anything else is left as is (mirrors ArithmeticExecutor).
        void jit_int_to_float_in_place(value::Value* val);
        void jit_set_return_float(JitContext* ctx, double val);

        void jit_box_int(value::Value* dest, int64_t val);
        void jit_box_float(value::Value* dest, double val);
        void jit_box_bool(value::Value* dest, int64_t val);
        void jit_box_null(value::Value* dest);

        void jit_locals_init(value::Value* base, size_t count);
        void jit_locals_cleanup(value::Value* base, size_t count);
        void jit_value_destroy(value::Value* dest);
        int64_t jit_values_equal(const value::Value* left, const value::Value* right);
        int64_t jit_values_not_equal(const value::Value* left, const value::Value* right);
    }

    // MYT-606: an ordering comparison of two boxed values (`order` is a
    // runtime::utils::NumericOrder) with the interpreter's rules
    // (utils::orderNumeric). Returns 0 or 1; returns kJitCompareError after
    // stashing the interpreter's error on ctx->pendingException otherwise.
    constexpr int64_t kJitCompareError = 2;
    int64_t jit_compare_values(const value::Value* left, const value::Value* right,
                               int64_t order, JitContext* ctx);

    void jit_call_function(JitContext* ctx, uint32_t nameIndex, size_t argCount);
    // IC-aware variant for CALL_STATIC: caches resolved FunctionMetadata at
    // the call-site IP so subsequent calls skip the program->getFunction
    // hashmap lookup. Static call sites are monomorphic (the qualified name
    // is a fixed bytecode operand), so the cache is single-entry, no shape
    // guard needed.
    void jit_call_function_ic(JitContext* ctx, size_t bytecodeOffset,
                              uint32_t nameIndex, size_t argCount);
    void jit_call_function_fast(JitContext* ctx, uint32_t funcIndex, size_t argCount);

    int64_t jit_generic_add(value::Value* result, const value::Value* left, const value::Value* right,
                              JitContext* ctx, uint64_t ip);
    int64_t jit_generic_sub(value::Value* result, const value::Value* left, const value::Value* right,
                              JitContext* ctx, uint64_t ip);
    int64_t jit_generic_mul(value::Value* result, const value::Value* left, const value::Value* right,
                              JitContext* ctx, uint64_t ip);
    int64_t jit_generic_div(value::Value* result, const value::Value* left, const value::Value* right,
                              JitContext* ctx, uint64_t ip);
    int64_t jit_generic_mod(value::Value* result, const value::Value* left, const value::Value* right,
                              JitContext* ctx, uint64_t ip);
    // MYT-611: NEG / INC / DEC (a GenericArithmetic::UnaryOp) of a boxed
    // operand, in place. Status; a non-numeric operand is the interpreter's
    // "... requires numeric value" as the pending exception.
    int64_t jit_generic_unary(value::Value* slot, int64_t op, JitContext* ctx, uint64_t ip);

    // MYT-611: a self tail-call loop that ran past the call-stack limit.
    // Stores the interpreter's stack-overflow error as the pending exception
    // (it used to be thrown through JIT frames, which ended the process).
    // funcMetadata is the looping function's FunctionMetadata (named in the trace).
    int64_t jit_raise_stack_overflow(JitContext* ctx, const void* funcMetadata);
    // The loaded-program index of `program`; the calling frame's when it is
    // not among the loaded programs.
    size_t jitProgramIndexOf(const JitContext* ctx, const bytecode::BytecodeProgram* program);

    // MYT-608: runtime errors raised from compiled code. Nothing is thrown
    // through generated frames (no unwind data): a helper stores the
    // interpreter's exact exception on ctx->pendingException and returns
    // kJitFault, and the emitter jumps to the compile's pending-exception
    // exit (emitStatusExit / emitRuntimeErrorExit).
    constexpr int64_t kJitOk = 0;
    constexpr int64_t kJitFault = 1;

    // Arithmetic faults, worded as the interpreter words them.
    enum class JitRuntimeError : uint32_t
    {
        DivisionByZero,      // DIV, DIV_INT, DIV_FLOAT
        ModuloByZero,        // generic MOD
        IntDivideByZero,     // INVOKE_INT_DIV
        IntModuloByZero,     // INVOKE_INT_MOD
        FloatDivideByZero,   // INVOKE_FLOAT_DIV
        ShiftOutOfRange,     // LEFT_SHIFT_OP / RIGHT_SHIFT_OP
    };
    int64_t jit_raise_runtime_error(JitContext* ctx, uint64_t ip, uint32_t kind);
    // MYT-625: THROW of the boxed Value at `exception`; always returns kJitFault.
    int64_t jit_throw_value(JitContext* ctx, const value::Value* exception);
    // RETHROW, at the end of a finally block; always returns kJitFault.
    int64_t jit_rethrow_value(JitContext* ctx, const value::Value* exception);
    // At every exit of a compiled async function: a script exception still
    // pending becomes the function's result, a rejected promise, as in the
    // interpreter. Other pending exceptions (an AWAIT deopt) stay pending.
    void jit_reject_async(JitContext* ctx);
    // MYT-609: stores the interpreter's RuntimeException(message) at ip as the
    // pending exception; returns kJitFault.
    int64_t jit_raise_runtime_message(JitContext* ctx, uint64_t ip, const std::string& message);
    // The NullPointerException of an access through null (NullAccessMessages).
    int64_t jit_raise_null_pointer(JitContext* ctx, uint64_t ip, const std::string& message);
    // MYT-749: the ARRAY_GET at `ip` read an element that was never set.
    int64_t jit_raise_unset_element(JitContext* ctx, uint64_t ip, int64_t index);
    // The ClassCastException of an access whose receiver or value is of a
    // class the static type did not rule out (ArrayErrorMessages).
    int64_t jit_raise_class_cast(JitContext* ctx, uint64_t ip, const std::string& message);
    // MYT-609: the unbox of a typed arithmetic op's (ADD_INT, MUL_FLOAT, ...)
    // boxed operand, as the interpreter's typed handler does it: the op's type
    // or its box, else the generic op's error. Status; payload into *out.
    int64_t jit_arith_unbox_int(const value::Value* val, int64_t* out, JitContext* ctx,
                                uint64_t ip, uint64_t isLeft);
    int64_t jit_arith_unbox_float(const value::Value* val, double* out, JitContext* ctx,
                                  uint64_t ip, uint64_t isLeft);
    // MYT-609: the strict unbox of an INVOKE_INT_* / INVOKE_FLOAT_* operand
    // (utils::PrimitiveUnbox): no int is promoted to a float.
    int64_t jit_invoke_unbox_int(const value::Value* val, int64_t* out, JitContext* ctx,
                                 uint64_t ip, uint64_t isReceiver);
    int64_t jit_invoke_unbox_float(const value::Value* val, double* out, JitContext* ctx,
                                   uint64_t ip, uint64_t isReceiver);
    // MYT-616: a null receiver or argument of the intrinsic at `ip` (INVOKE_INT_*
    // / FLOAT / BOOL / STRING): stores the interpreter's NullPointerException
    // (PrimitiveUnbox::nullOperandMessage) as pending and returns kJitFault.
    int64_t jit_raise_null_intrinsic_operand(JitContext* ctx, uint64_t ip, uint64_t isReceiver);

    // The interpreter's error for a failed array access at `ip` (bad receiver,
    // index out of bounds, single-index store into a multi-dim array).
    int64_t jit_raise_array_error(JitContext* ctx, const value::Value* array,
                                  int64_t index, uint64_t ip);

    void jit_value_copy(value::Value* dest, const value::Value* src);
    void jit_value_move(value::Value* dest, value::Value* src);
    void jit_set_return_boxed(JitContext* ctx, const value::Value* val);
    void jit_value_swap(value::Value* a, value::Value* b);

    // MYT-259: OSR-emitted RETURN/RETURN_VALUE push the function's return
    // value onto the interpreter's operand stack, then exit OSR at the
    // RETURN_VALUE bytecode offset. The interpreter then dispatches the
    // RETURN_VALUE opcode normally (handleReturnValue: pop operand stack,
    // pop call frame, restore caller IP, async-promise-wrap if needed).
    // This lets OSR support loops with early-return statements (a very
    // common pattern: `for (...) { if (cond) return x; }`) without the
    // OSR-exit-IP-only mechanism falling through past the loop body.
    void jit_osr_push_value(JitContext* ctx, const value::Value* val);
    void jit_osr_push_int(JitContext* ctx, int64_t val);
    void jit_osr_push_float(JitContext* ctx, double val);
    void jit_osr_push_bool(JitContext* ctx, int64_t val);

    void jit_push_string(value::Value* dest,
                          const vm::bytecode::BytecodeProgram* prog,
                          uint32_t constIndex);

    // MYT-608: kJitOk, or kJitFault for a negative size (the interpreter's
    // "Array [dimension ]size cannot be negative" is then pending).
    int64_t jit_new_array(value::Value* dest, JitContext* ctx,
                          uint32_t typeIndex, int64_t size, uint64_t ip);
    int64_t jit_new_array_typeparam(value::Value* dest, JitContext* ctx,
                                    uint32_t typeIndex, int64_t size, uint64_t ip);
    int64_t jit_new_array_multi(value::Value* dest, JitContext* ctx,
                                uint32_t typeIndex,
                                uint32_t totalDims,
                                uint32_t specifiedDims,
                                uint64_t ip);
    int64_t jit_raise_negative_array_size(JitContext* ctx, int64_t size, uint64_t ip,
                                          int64_t isDimension);
    // MYT-608: element access is bounds-checked and returns kJitOk or
    // kJitFault (error already on ctx->pendingException, `dest` untouched).
    int64_t jit_array_get(value::Value* dest, const value::Value* array,
                          int64_t index, JitContext* ctx, uint64_t ip);
    int64_t jit_array_set(const value::Value* array, int64_t index,
                          const value::Value* newValue, JitContext* ctx, uint64_t ip);

    void jit_call_method(JitContext* ctx, uint32_t methodNameIndex, size_t argCount);

    // MYT-163: extract the ClassDefinition* from a receiver Value. Used by the
    // speculative-inlining shape guard. Returns the raw ClassDefinition pointer
    // for an ObjectInstance receiver; returns nullptr for any other variant
    // (ValueObject, primitive, null, array, lambda, ...). Nullptr always
    // mismatches the cached shape and triggers the fallback path, which is the
    // correct behaviour — a mid-function receiver-kind change falls through to
    // the generic jit_call_method_ic.
    const void* jit_extract_classdef(const value::Value* receiver);

    // MYT-172 AC #3: returns a pointer to the receiver's field-vector data
    // (Value[N]) for use by the JIT inline field-IC GET fast path. Returns
    // nullptr when the receiver isn't an ObjectInstance/ValueObject, when
    // the bridge is null, or when an ObjectInstance hasn't yet had its
    // fieldVector populated (lazy init). Callers branch to the slow-path
    // helper on null. Bypassing the IC table & name resolution is the
    // entire point — this helper does no map lookups.
    const value::Value* jit_field_data_const(const value::Value* receiver) noexcept;

    // MYT-191: thin inline-IC SET helper. Writes *newValue into the
    // ObjectInstance receiver's field[fieldIndex] using the write-barrier-
    // correct setFieldByIndex path, then mirrors *destSlot = *newValue so
    // the destination stack slot holds the assigned value (matching the
    // semantics of jit_set_field_ic). Returns false on any bail condition
    // (null pointers, non-ObjectInstance receiver including ValueObject, or
    // out-of-range fieldIndex) so the caller can jump to the slow path
    // which handles ValueObject CoW and IC table maintenance.
    bool jit_field_set_at(value::Value* destSlot,
                          const value::Value* receiverSlot,
                          size_t fieldIndex,
                          const value::Value* newValue) noexcept;

    // CALL_METHOD with inline-cache fast path. Mirrors emitGetFieldOp/jit_get_field_ic
    // pattern: emitter passes the bytecode IP, helper looks up MethodInlineCache by
    // offset, on monomorphic/polymorphic shape match dispatches via pre-resolved
    // funcMetadata (skipping name resolution). On miss falls back to jit_call_method
    // and populates the cache from the resolved metadata.
    void jit_call_method_ic(JitContext* ctx,
                             size_t bytecodeOffset,
                             uint32_t methodNameIndex,
                             size_t argCount,
                             ic::MethodInlineCache* siteCache);

    // The name a frame of `funcMetadata` shows, interned in the program that
    // owns it.
    uint32_t jitFrameNameId(const bytecode::BytecodeProgram& program, const void* funcMetadata);

    // MYT-315: direct JIT-to-JIT method dispatch. Called from the JIT emitter
    // after an inline shape guard has matched and the IC entry holds a non-null
    // cached JitFunction pointer. Skips jit_call_method_ic's IC lookup +
    // callMethodFromJitDirect mini-interpreter; the cachedJit pointer is
    // called directly via a standard C function-pointer invocation inside
    // this helper.
    //
    // Caller responsibility: receiver + args must already be marshalled into
    // ctx->callArgs[0..argCountPlusReceiver-1] in the same layout
    // jit_call_method_ic expects. `argCountPlusReceiver` is the parameter count
    // including the receiver (i.e. argCount + 1).
    // `calleeProgram` and `funcMetadata` must describe the program/function
    // that owns `cachedJit`; library callees must not run against the caller's
    // constant pool. `frameNameId` is the callee's name interned in that
    // program (jitFrameNameId), so the call does not hash the name.
    //
    // Stores any thrown exception on ctx->pendingException (the same channel
    // jit_call_method_ic uses); the JIT caller's emit pattern is unchanged
    // from the existing IC slow path.
    void jit_call_method_direct(JitContext* ctx,
                                 const void* cachedJit,
                                 const bytecode::BytecodeProgram* calleeProgram,
                                 const void* funcMetadata,
                                 size_t argCountPlusReceiver,
                                 uint32_t frameNameId);

    // MYT-322: minimum callee instruction count required to take the direct
    // JIT-to-JIT function dispatch path through jit_call_function_direct.
    // Smaller callees stay on callFunctionFromJit's mini-interpret path:
    // their bodies fit in a handful of opcodes and the per-call cost is
    // dominated by asmjit's cc.new_stack prologue (the cause of the original
    // MYT-321 +56% generic_dispatch_hot.mt regression). Tuned against
    // function_entry_tier_hot (~1 instr leaves), generic_dispatch_hot (~2
    // instr matches<T>), function_call_hot (3 instr distanceSq), and
    // static_call_hot (1-4 instr). Bigger callees (list scans, JSON-style
    // accessors) cross the threshold and take the direct path.
    constexpr size_t MIN_DIRECT_CALL_INSTRUCTION_COUNT = 15;

    // Free-function direct JIT-to-JIT dispatch counterpart to
    // jit_call_method_direct. Caller pre-resolves frame name and callee
    // programIndex; library callees route correctly because both describe
    // the callee. Void-returning — results travel via ctx->returnValue /
    // ctx->pendingException.
    struct JitDirectCallArgs {
        const void* cachedJit;
        const bytecode::BytecodeProgram* calleeProgram;
        const void* funcMetadata;
        bytecode::FunctionNameHandle frameName;
        size_t calleeProgramIndex;
        size_t argCount;
    };
    void jit_call_function_direct(JitContext* ctx, const JitDirectCallArgs& args);

    // Protocol fast leaves for hot generic `K.hashCode()` / `K.equals(K)`
    // call sites. The JIT emitter shape-guards the receiver before calling
    // these; the helper still validates the primitive-wrapper layout and
    // returns false so the emitted slow path can preserve normal dispatch
    // semantics for unusual values.
    bool jit_try_primitive_protocol_hash(value::Value* out,
                                         const value::Value* receiver);
    bool jit_try_primitive_protocol_equals(value::Value* out,
                                           const value::Value* receiver,
                                           const value::Value* arg);

    // MYT-274 Phase 2 v2: structural-equality JIT helpers. Compute hash /
    // equality of int-only-field user classes directly from raw memory.
    // Mirror the interpreter executors (ObjectExecutor::handleStruct*Int)
    // but callable from JIT-emitted code so methods that reduce to a
    // single STRUCT_HASH_INT / STRUCT_EQ_INT compile and inline.
    int64_t jit_struct_hash_int(const value::Value* receiver,
                                uint64_t fieldCount,
                                const uint64_t* slots);
    int64_t jit_struct_eq_int(const value::Value* thisVal,
                              const value::Value* otherVal,
                              uint64_t fieldCount,
                              const uint64_t* slots);

    // MYT-152: global/field variable access from JIT-compiled OSR loops.
    // Mirrors VariableExecutor::handleLoadVar / handleStoreVar including the
    // findVariable -> instance-field -> static-field fallback chain. Throws
    // are caught and stored in ctx->pendingException.
    void jit_load_var(value::Value* dest, JitContext* ctx, uint32_t nameIndex);
    void jit_store_var(JitContext* ctx, uint32_t nameIndex,
                       const value::Value* val);
    // MYT-208: DECLARE_VAR — registers a new global with the value popped
    // from the operand stack. Used in the JIT emitter for the rare-but-real
    // case where a function's metadata range trails into top-level globals.
    void jit_declare_var(JitContext* ctx, uint32_t nameIndex, uint32_t typeIndex,
                         const value::Value* val, uint8_t isFinal);

    // MYT-738: STRING_BUILD on `count` boxed operands, which lie next to each
    // other. The text replaces the first one, the others are destroyed. kJitOk,
    // or kJitFault with the exception of a toString() pending and the operands
    // as they were.
    int64_t jit_string_build(value::Value* operands, uint64_t count, JitContext* ctx);

    // MYT-738: GET_STATIC and SET_STATIC of the instruction at `ip`, with the
    // interpreter's checks (StaticFieldBindings). kJitOk, or kJitFault with the
    // interpreter's error pending.
    int64_t jit_get_static(value::Value* dest, JitContext* ctx, uint64_t ip);
    int64_t jit_set_static(JitContext* ctx, const value::Value* newValue, uint64_t ip);

    // MYT-147: iterator protocol helpers. The receiver is in *dest, and the
    // result, also the null of close(), replaces it there.
    void jit_iterator_get     (value::Value* dest, JitContext* ctx, uint64_t ip, uint64_t sourceKind);
    void jit_iterator_has_next(value::Value* dest, JitContext* ctx, uint64_t ip);
    void jit_iterator_next    (value::Value* dest, JitContext* ctx);
    void jit_iterator_close   (value::Value* dest, JitContext* ctx);

    int64_t jit_instanceof(const value::Value* val, JitContext* ctx,
                           const vm::bytecode::BytecodeProgram* prog,
                           uint32_t typeIndex);
    // MYT-228 / MYT-601: INSTANCEOF_TYPEPARAM JIT helper: the interpreter's
    // TypeExecutor::isInstanceOfBoundType. An unbound parameter stashes the interpreter's
    // error on ctx->pendingException.
    int64_t jit_instanceof_typeparam(const value::Value* val,
                                      JitContext* ctx,
                                      uint32_t typeIndex);
    // MYT-608: kJitOk, or kJitFault with the interpreter's cast error pending.
    int64_t jit_cast(value::Value* dest, const value::Value* src, JitContext* ctx,
                     const vm::bytecode::BytecodeProgram* prog, uint32_t typeIndex,
                     uint64_t ip);
    // MYT-752: CHECK_TYPE (TypeExecutor::primitiveAt), with the same results.
    int64_t jit_check_type(value::Value* dest, const value::Value* src, JitContext* ctx,
                           const vm::bytecode::BytecodeProgram* prog, uint32_t typeIndex,
                           uint64_t ip);
    // MYT-601: CAST_TYPEPARAM JIT helper. Runs the interpreter's cast
    // (TypeExecutor::castToBoundType) with the error location at `ip`; a failed
    // cast is stashed on ctx->pendingException.
    void jit_cast_typeparam(value::Value* dest, const value::Value* src,
                             JitContext* ctx,
                             uint32_t typeIndex,
                             uint64_t ip);
    // MYT-228: BIND_TYPE_ARGS JIT helper. Mirrors
    // TypeExecutor::handleBindTypeArgs — reads the operand vector inline
    // from the instruction (passed via the BytecodeProgram + IP) and
    // populates ExecutionContext::pendingTypeArgs. Invoked once per
    // generic call site; non-generic call sites never emit BIND_TYPE_ARGS,
    // so the JIT hot path is unaffected.
    void jit_bind_type_args(JitContext* ctx, uint64_t ip);
    void jit_new_object(value::Value* dest, JitContext* ctx,
                         uint32_t classIndex, size_t argCount);
    void jit_new_value_object(value::Value* dest, JitContext* ctx,
                              uint32_t classIndex, size_t argCount);
    // LAMBDA, the instruction at that offset; `locals` are the function's.
    void jit_make_lambda(JitContext* ctx, uint64_t instruction, const value::Value* locals, value::Value* dest);
    // A variable that lambdas read by reference was assigned.
    void jit_share_local(JitContext* ctx, uint64_t slot, const value::Value* local);
    // MYT-208: stack-promoted allocation. Same calling convention as
    // jit_new_object; produces a STACK_OBJECT-tagged Value (or OBJECT if
    // VM-side fallback fired for a non-trivial ctor).
    void jit_new_stack(value::Value* dest, JitContext* ctx,
                        uint32_t classIndex, size_t argCount);
    // MYT-721: the same three for an instruction that names its constructor
    // (its class has several of this arity). `opcode` is the instruction's.
    void jit_new_with_constructor(value::Value* dest, JitContext* ctx, uint32_t classIndex, size_t argCount,
                                  uint32_t signatureIndex, uint32_t opcode);
    // Per-scope NEW_STACK release helpers. Mirror the interpreter cases in
    // VirtualMachineDispatch_Routing.cpp. Empty-slice LEAVE path costs ~5-10
    // cycles (one branch + one decrement); non-empty path pays per-released
    // slot. ENTER is essentially a single inc + store.
    void jit_stack_scope_enter(JitContext* ctx);
    void jit_stack_scope_leave(JitContext* ctx);
    void jit_object_to_value(value::Value* val);
    // MYT-631: VALUE_TO_OBJECT, in place. Same result as the interpreter's
    // ObjectExecutor::handleValueToObject.
    void jit_value_to_object(value::Value* val);
    void jit_create_promise(JitContext* ctx, value::Value* val);
    void jit_object_to_value_create_promise(JitContext* ctx, value::Value* val);

    // AWAIT: replaces the promise in `val` by its value. A pending promise
    // is waited for in place (VirtualMachine::awaitFromJit): the compiled
    // frame cannot be suspended, nor its call run again from the start. A
    // rejection, or a `val` that is no promise, is stashed on
    // ctx->pendingException, like every helper's error; emitAwaitOp checks
    // for it and leaves through the function's exception exit. Does nothing
    // when an earlier helper stashed an exception: `val` is garbage then.
    void jit_await(JitContext* ctx, value::Value* val, uint64_t bytecodeOffset);
    // The first half of jit_await, for OSR loops: 0 when `val` is not a
    // settled value, untouched. The loop then leaves for the interpreter.
    int64_t jit_await_settled(JitContext* ctx, value::Value* val);

    extern "C" {
        void jit_osr_write_local(JitContext* ctx, size_t slot, const value::Value* val);
        void jit_osr_exit(JitContext* ctx, uint64_t exitOffset);

        // MYT-251: push/pop the JIT-inlined callee's owner class for
        // field/method access validation. Without these, an inlined
        // ListIterator::hasNext body running inside a FilteringIterator
        // OSR loop fails the private-field check on this.currentIndex
        // because validate sees ctx->callingClassName == FilteringIterator.
        // Push at inlined body entry, pop at body exit. Stack handles
        // nested inlining; emitted via cc.invoke from emitInlineCalleeBody.
        void jit_push_inlined_class(JitContext* ctx, const char* name);
        void jit_pop_inlined_class(JitContext* ctx);
    }

    // MYT-611: both return kJitOk / kJitFault. A null or non-object receiver
    // and an access violation are the interpreter's exceptions, stored on
    // ctx->pendingException (they used to be thrown through JIT frames, or
    // the receiver was dereferenced unchecked).
    // `cache` is the site's cache, or null when the code was compiled without
    // feedback.
    int64_t jit_get_field_ic(value::Value* dest, const value::Value* object,
                             JitContext* ctx, size_t bytecodeOffset,
                             uint32_t fieldNameIndex, const ic::FieldInlineCache* cache);

    int64_t jit_set_field_ic(value::Value* destValue, const value::Value* object,
                             const value::Value* newValue,
                             JitContext* ctx, size_t bytecodeOffset,
                             uint32_t fieldNameIndex, const ic::FieldInlineCache* cache);

    // MYT-346: speculative-inline value-class temp materialisation. Used by
    // emitInlineLocalCopy when the inlined callee body writes its own field(s)
    // and the receiver is a VALUE_OBJECT (eligibility variant
    // INLINE_VALUE_REQUIRES_MATERIALISATION). Acquires a fresh ObjectInstance
    // from the pool, batch-loads the value-class fields via loadFromValueObject,
    // and writes an OBJECT-tagged Value into destLocal — mirroring
    // VirtualMachine::callMethodFromJitDirect(const Value&,...). The inlined
    // body's subsequent LOAD_LOCAL 0 / GET_FIELD / SET_FIELD then operate on a
    // normal ObjectInstance; mutation works and is discarded when the inlined
    // frame's local slot destructs via the existing emitInlineLocalDestroy path
    // (ObjectInstancePool::SlotDeleter recycles the instance).
    //
    // Defensive non-VALUE_OBJECT sources (OBJECT / STACK_OBJECT) get a plain
    // byte copy: the shape guard already filtered, but the helper handles them
    // so the emitter has a single code path.
    void jit_materialise_value_receiver_into_local(value::Value* destLocal,
                                                    const value::Value* sourceReceiver);

    int64_t* jit_array_get_raw_int_ptr(const value::Value* array);

    // String primitive-method helpers (paired with INVOKE_STRING_* opcodes).
    // Operate directly on boxed Values living on the JIT operand stack —
    // emitter passes lea(boxedBase + slot*VALUE_SIZE) for receiver/arg/dest.
    // No-throw: std::string operations only fail on OOM (catastrophic) and
    // type mismatches return a safe default rather than raising.
    int64_t jit_invoke_string_length(const value::Value* receiver);
    int64_t jit_invoke_string_is_empty(const value::Value* receiver);
    int64_t jit_invoke_string_equals(const value::Value* receiver, const value::Value* arg);
    void jit_invoke_string_concat(value::Value* dest,
                                  const value::Value* receiver,
                                  const value::Value* arg);

    struct JitArrayInfo {
        int64_t* data;     // raw int pointer (nullptr if heterogeneous or multi-dim)
        int64_t  length;   // element count
    };
    // kJitOk or kJitFault (not an array). Multi-dim arrays report their
    // length with a null data pointer, as the interpreter's ARRAY_LENGTH does.
    int64_t jit_array_extract_info(const value::Value* array, JitArrayInfo* out,
                                   JitContext* ctx, uint64_t ip);

    int64_t jit_array_get_field(value::Value* dest, const value::Value* array,
                                int64_t index,
                                const vm::bytecode::BytecodeProgram* prog,
                                uint32_t fieldNameIndex,
                                JitContext* ctx, uint64_t ip);

    int64_t jit_array_set_field(const value::Value* array, int64_t index,
                                const value::Value* newValue,
                                const vm::bytecode::BytecodeProgram* prog,
                                uint32_t fieldNameIndex,
                                JitContext* ctx, uint64_t ip);
}
