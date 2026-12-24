#include "JitEmissionState.hpp"
#include "JitCompiler_Objects.hpp"
#include "JitCompiler.hpp"
#include "JitCodeCache.hpp"
#include "JitHelpers.hpp"
#include "NativeStoreCallGate.hpp"
#include "ic/InlineCacheTable.hpp"
#include "ic/TypeFeedbackCollector.hpp"
#include "../optimization/InlineAnalysis.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include <asmjit/x86.h>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    bool emitCallStaticOp(JitEmissionState& s,
                          const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        uint32_t nameIndex = static_cast<uint32_t>(instr.inlineOperands[0]);
        size_t argCount = instr.inlineOperands[1];
        if (argCount > JitContext::MAX_CALL_ARGS)
        {
            s.compileFailed = true;
            return true;
        }
        if (tryEmitInlinedStaticCall(s, instr))
            return true;
        emitBoxCallArgs(s, argCount);
        emitPopAndDestroyArgs(s, argCount);
        // Pass the call-site IP so jit_call_function_ic can cache the resolved
        // FunctionMetadata. Static call sites are monomorphic by definition;
        // the cache eliminates the per-call program->getFunction hashmap probe.
        Gp ipReg = cc.new_gp64();
        cc.mov(ipReg, static_cast<int64_t>(s.currentIP));
        Gp niReg = cc.new_gp64();
        cc.mov(niReg, static_cast<int64_t>(nameIndex));
        Gp acReg = cc.new_gp64();
        cc.mov(acReg, static_cast<int64_t>(argCount));
        InvokeNode* callInv;
        cc.invoke(Out(callInv), reinterpret_cast<uint64_t>(jit_call_function_ic),
                  FuncSignature::build<void, JitContext*, size_t, uint32_t, size_t>());
        callInv->set_arg(0, s.ctxPtr);
        callInv->set_arg(1, ipReg);
        callInv->set_arg(2, niReg);
        callInv->set_arg(3, acReg);
        // MYT-601: a failed callee leaves no result; stop here.
        emitPendingExceptionExit(s);
        emitReturnValueCopyBoxed(s);
        return true;
    }

    // Original (non-inlined) CALL_METHOD emission. Used as the slow path of
    // tryEmitInlinedMethodCall when the shape guard misses, and as the direct
    // emission when the site is not eligible for inlining.
    //
    // Marshals receiver + args into ctx->callArgs[], cleans the caller's
    // boxed operand stack, invokes jit_call_method_ic (which handles IC
    // lookup and either direct JIT→JIT dispatch or the interpreter path),
    // then copies the return value back onto the operand stack.
    void emitCallMethodOpGeneric(JitEmissionState& s,
                                 const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        uint32_t methodNameIndex = static_cast<uint32_t>(instr.inlineOperands[0]);
        size_t argCount = instr.inlineOperands[1];
        emitMarshalReceiver(s, argCount);
        emitBoxCallArgs(s, argCount, 1);
        for (size_t i = 0; i < argCount; ++i)
        {
            SlotType at = popType(s);
            if (isBoxedSlotType(at))
                emitValueDestroy(s, s.stackDepth - static_cast<int>(argCount) + static_cast<int>(i));
        }
        // MYT-611: a primitive receiver left nothing in the boxed stack.
        if (isBoxedSlotType(popType(s)))
            emitValueDestroy(s, s.stackDepth - static_cast<int>(argCount) - 1);
        s.stackDepth -= static_cast<int>(argCount) + 1;
        Gp ipReg = cc.new_gp64();
        cc.mov(ipReg, static_cast<int64_t>(s.currentIP));
        Gp miReg = cc.new_gp64();
        cc.mov(miReg, static_cast<int64_t>(methodNameIndex));
        Gp acReg = cc.new_gp64();
        cc.mov(acReg, static_cast<int64_t>(argCount));

        auto* siteCache = s.typeFeedback
            ? &s.typeFeedback->getICTable().getMethodIC(s.program.siteKey(s.currentIP)) : nullptr;
        Gp cacheReg = cc.new_gp64();
        cc.mov(cacheReg, reinterpret_cast<uint64_t>(siteCache));

        InvokeNode* callInv;
        cc.invoke(Out(callInv), reinterpret_cast<uint64_t>(jit_call_method_ic),
                  FuncSignature::build<void, JitContext*, size_t, uint32_t, size_t, void*>());
        callInv->set_arg(0, s.ctxPtr);
        callInv->set_arg(1, ipReg);
        callInv->set_arg(2, miReg);
        callInv->set_arg(3, acReg);
        callInv->set_arg(4, cacheReg);
        // MYT-601: a failed callee leaves no result; stop here.
        emitPendingExceptionExit(s);

        emitReturnValueCopyBoxed(s);
    }

    // Lazy lookup of the callee's JIT pointer. The IC entry's cachedJit slot
    // is populated at IC fill time, which is BEFORE the callee tiers up. So
    // that slot is null on hot benchmarks where caller and callee tier up in
    // parallel. Falls back to a fresh JitCodeCache lookup against the entry's
    // qualified name. Returns nullptr for value-class receivers, missing
    // metadata, or no JIT entry yet.
    const void* resolveCachedJit(JitEmissionState& s,
                                  const ic::MethodICEntry& entry)
    {
        if (entry.receiverIsValueObject || entry.checksArgument) return nullptr;
        const auto* funcMeta = static_cast<const bytecode::BytecodeProgram::FunctionMetadata*>(
            entry.funcMetadata);
        if (!funcMeta || !entry.program) return nullptr;
        if (entry.cachedJit) return entry.cachedJit;
        if (!s.codeCache) return nullptr;
        return reinterpret_cast<const void*>(
            s.codeCache->lookup(entry.program->id(), entry.qualifiedName));
    }

    // Shared by tryEmitDirectMethodCall and the POLY inliner's rejected-arm
    // branch. Mirrors emitCallMethodOpGeneric's marshal+cleanup half without
    // the cc.invoke to jit_call_method_ic.
    void emitMethodCallMarshalAndCleanup(JitEmissionState& s, size_t argCount)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        int objIdx = s.stackDepth - static_cast<int>(argCount) - 1;
        Gp destAddr = cc.new_gp64();
        cc.lea(destAddr, Mem(s.ctxPtr, offsetof(JitContext, callArgs)));
        Gp srcAddr = cc.new_gp64();
        cc.lea(srcAddr, Mem(s.boxedBase, static_cast<int32_t>(objIdx * valueSize)));
        InvokeNode* cpInv;
        cc.invoke(Out(cpInv), reinterpret_cast<uint64_t>(jit_value_copy),
                  FuncSignature::build<void, value::Value*, const value::Value*>());
        cpInv->set_arg(0, destAddr);
        cpInv->set_arg(1, srcAddr);

        emitBoxCallArgs(s, argCount, 1);
        for (size_t i = 0; i < argCount; ++i)
        {
            SlotType at = popType(s);
            if (isBoxedSlotType(at))
                emitValueDestroy(s, s.stackDepth - static_cast<int>(argCount) + static_cast<int>(i));
        }
        popType(s);
        emitValueDestroy(s, s.stackDepth - static_cast<int>(argCount) - 1);
        s.stackDepth -= static_cast<int>(argCount) + 1;
    }

    static void emitMethodDirectInvoke(JitEmissionState& s,
                                        const void* cachedJit,
                                        const bytecode::BytecodeProgram* calleeProgram,
                                        const void* funcMetadata,
                                        size_t argCountPlusReceiver)
    {
        auto& cc = s.cc;
        Gp cjReg = cc.new_gp64();
        cc.mov(cjReg, reinterpret_cast<uint64_t>(cachedJit));
        Gp progReg = cc.new_gp64();
        cc.mov(progReg, reinterpret_cast<uint64_t>(calleeProgram));
        Gp metaReg = cc.new_gp64();
        cc.mov(metaReg, reinterpret_cast<uint64_t>(funcMetadata));
        Gp acReg = cc.new_gp64();
        cc.mov(acReg, static_cast<int64_t>(argCountPlusReceiver));
        Gp nameReg = cc.new_gp64();
        cc.mov(nameReg, static_cast<int64_t>(jitFrameNameId(*calleeProgram, funcMetadata)));
        InvokeNode* dcInv;
        cc.invoke(Out(dcInv),
                  reinterpret_cast<uint64_t>(jit_call_method_direct),
                  FuncSignature::build<void, JitContext*, const void*,
                                       const bytecode::BytecodeProgram*,
                                       const void*, size_t, uint32_t>());
        dcInv->set_arg(0, s.ctxPtr);
        dcInv->set_arg(1, cjReg);
        dcInv->set_arg(2, progReg);
        dcInv->set_arg(3, metaReg);
        dcInv->set_arg(4, acReg);
        dcInv->set_arg(5, nameReg);
        // MYT-601: a failed callee leaves no result; stop here.
        emitPendingExceptionExit(s);
    }

    static bool tryEmitDirectMethodCall(JitEmissionState& s,
                                         const bytecode::BytecodeProgram::Instruction& instr)
    {
        if (!s.typeFeedback) return false;
        auto& icTable = s.typeFeedback->getICTable();
        if (!icTable.hasMethodIC(s.program.siteKey(s.currentIP))) return false;

        auto& cache = icTable.getMethodIC(s.program.siteKey(s.currentIP));
        if (cache.state != ic::ICState::MONOMORPHIC &&
            cache.state != ic::ICState::POLYMORPHIC)
            return false;

        bool anyCachedJit = false;
        for (uint8_t i = 0; i < cache.entryCount; ++i)
        {
            if (resolveCachedJit(s, cache.entries[i]))
            {
                anyCachedJit = true;
                break;
            }
        }
        if (!anyCachedJit) return false;

        const size_t argCount = instr.inlineOperands[1];
        if (argCount + 1 > JitContext::MAX_CALL_ARGS) return false;

        const int receiverStackIdx = s.stackDepth - static_cast<int>(argCount) - 1;
        if (receiverStackIdx < 0) return false;

        // Boxed-mode required: callArgs marshalling, emitReturnValueCopyBoxed,
        // and the shape-guard's boxed-receiver extract all rely on the boxed
        // operand stack.
        if (!s.usesBoxedTypes) return false;

        auto& cc = s.cc;

        asmjit::Label slowLabel = cc.new_label();
        asmjit::Label joinLabel = cc.new_label();

        const InlineEmitStateSnapshot snap = snapshotEmitStateForInline(s);

        if (cache.state == ic::ICState::MONOMORPHIC)
        {
            const auto& entry = cache.entries[0];
            const void* monoTarget = resolveCachedJit(s, entry);
            if (!monoTarget || !entry.shape)
            {
                // Defensive — the anyCachedJit gate above should exclude this.
                return false;
            }

            emitInlineShapeGuard(s, receiverStackIdx, entry.shape, slowLabel);
            emitMethodCallMarshalAndCleanup(s, argCount);
            emitMethodDirectInvoke(s, monoTarget, entry.program,
                                   entry.funcMetadata, argCount + 1);
            emitReturnValueCopyBoxed(s);
            cc.jmp(joinLabel);
        }
        else
        {
            // POLY: chained guards over up-to-4 cached shapes. Mirrors
            // emitInlinedMethodCallPoly's guard chain.
            const uint8_t entryCount = cache.entryCount;

            std::vector<asmjit::Label> nextCheckLabels;
            nextCheckLabels.reserve(entryCount > 0
                                    ? static_cast<size_t>(entryCount - 1) : 0);
            for (uint8_t i = 0; i + 1 < entryCount; ++i)
                nextCheckLabels.push_back(cc.new_label());

            Gp classDefReg = emitExtractReceiverClassDef(s, receiverStackIdx);

            for (uint8_t i = 0; i < entryCount; ++i)
            {
                if (i > 0) cc.bind(nextCheckLabels[i - 1]);

                const auto& entry = cache.entries[i];
                const asmjit::Label missLabel = (i + 1 < entryCount)
                    ? nextCheckLabels[i]
                    : slowLabel;

                const void* polyTarget = resolveCachedJit(s, entry);
                if (!polyTarget || !entry.shape)
                {
                    // Entry has no JIT'd callee yet — skip to next guard.
                    cc.jmp(missLabel);
                    continue;
                }

                emitInlineShapeGuardReusingClassDef(s, classDefReg,
                                                    entry.shape, missLabel);

                // Each shape's body runs from the pre-call snapshot. Iter 0
                // already has snap state; iterations 1+ must restore.
                if (i > 0) restoreEmitStateForInline(s, snap);

                emitMethodCallMarshalAndCleanup(s, argCount);
                emitMethodDirectInvoke(s, polyTarget, entry.program,
                                       entry.funcMetadata, argCount + 1);
                emitReturnValueCopyBoxed(s);
                cc.jmp(joinLabel);
            }
        }

        cc.bind(slowLabel);
        restoreEmitStateForInline(s, snap);
        emitCallMethodOpGeneric(s, instr);
        // emitCallMethodOpGeneric ends with its own emitReturnValueCopyBoxed,
        // so the slow path falls through to joinLabel with the operand stack
        // in the same configuration the fast path leaves it in.

        cc.bind(joinLabel);
        return true;
    }

    static bool siteNeedsNativeStoreCheck(JitEmissionState& s,
                                          const bytecode::BytecodeProgram::Instruction& instr)
    {
        if (!s.typeFeedback) return false;
        auto& icTable = s.typeFeedback->getICTable();
        if (!icTable.hasMethodIC(s.program.siteKey(s.currentIP))) return false;
        const std::string& rawMethodName =
            s.program.getConstantPool().getString(static_cast<uint32_t>(instr.inlineOperands[0]));
        return siteMayReachNativeStore(icTable.getMethodIC(s.program.siteKey(s.currentIP)), rawMethodName,
                                       instr.inlineOperands[1]);
    }

    bool emitCallMethodOp(JitEmissionState& s,
                          const bytecode::BytecodeProgram::Instruction& instr)
    {
        size_t argCount = instr.inlineOperands[1];
        if (argCount + 1 > JitContext::MAX_CALL_ARGS)
        {
            s.compileFailed = true;
            return true;
        }
        // MYT-611: a primitive receiver has no Value to guard or inline on;
        // the generic path boxes it.
        if (receiverIsPrimitiveSlot(s, argCount))
        {
            emitCallMethodOpGeneric(s, instr);
            return true;
        }
        if (tryEmitProtocolFastMethodCall(s, instr))
            return true;
        // MYT-617: the inlined and direct paths below guard on the receiver's
        // ClassDefinition only, which a store-backed HashMap / HashSet shares
        // with a script-path one. When the IC was warmed by a script-path map
        // and the method is one the native store intercepts, take the generic
        // call, whose helper checks the store first (NativeStoreCallGate.hpp).
        if (siteNeedsNativeStoreCheck(s, instr))
        {
            emitCallMethodOpGeneric(s, instr);
            return true;
        }
        // Speculative inlining. On success the helper emits both the
        // shape-guarded fast path and the slow-path fallback. On ineligible
        // sites it returns false and we emit the generic path.
        if (tryEmitInlinedMethodCall(s, instr))
            return true;
        // Direct JIT-to-JIT dispatch when the IC entry has a cached
        // JitFunction pointer. The shape guard + direct call skips the IC
        // mini-interpreter for the hot path. Falls through to
        // emitCallMethodOpGeneric when no entry has a cached JIT pointer
        // (callee not JIT'd yet).
        if (tryEmitDirectMethodCall(s, instr))
            return true;
        emitCallMethodOpGeneric(s, instr);
        return true;
    }
}
