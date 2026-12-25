#include "JitCompiler_Joins.hpp"
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    // LAMBDA: the locals are written through to memory, the helper reads the
    // captured ones there.
    bool emitLambdaOp(JitEmissionState& s)
    {
        if (!s.usesBoxedTypes || s.inlineLocalsBase != 0)
        {
            s.compileFailed = true;
            return true;
        }
        auto& cc = s.cc;
        flushAllHints(s);
        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * JitEmissionState::VALUE_SIZE)));
        Gp instruction = cc.new_gp64();
        cc.mov(instruction, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv = nullptr;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_make_lambda),
                  FuncSignature::build<void, JitContext*, uint64_t, const value::Value*, value::Value*>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, instruction);
        inv->set_arg(2, s.localsBase);
        inv->set_arg(3, dest);
        emitPendingExceptionExit(s);
        s.slotTypes.push_back(SlotType::BOXED);
        s.stackDepth++;
        return true;
    }

    void emitShareLocal(JitEmissionState& s, size_t slot)
    {
        if (s.inlineLocalsBase != 0 || !s.lambdas.byReference.contains(slot)) return;
        if (!s.usesBoxedTypes)
        {
            requestBoxedMode(s);
            return;
        }
        auto& cc = s.cc;
        Gp local = cc.new_gp64();
        cc.lea(local, Mem(s.localsBase, static_cast<int32_t>(slot * s.localStride)));
        Gp index = cc.new_gp64();
        cc.mov(index, static_cast<int64_t>(slot));
        InvokeNode* inv = nullptr;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_share_local),
                  FuncSignature::build<void, JitContext*, uint64_t, const value::Value*>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, index);
        inv->set_arg(2, local);
    }
}
