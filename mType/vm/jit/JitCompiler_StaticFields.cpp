#include "JitEmissionState.hpp"
#include "JitCompiler_Objects.hpp"
#include "JitHelpers.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>

// MYT-738: GET_STATIC and SET_STATIC, a helper call each. The value of a static
// field is BOXED: it is what the field holds, whoever stored it.
namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    bool emitGetStaticOp(JitEmissionState& s)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_get_static),
                  FuncSignature::build<int64_t, value::Value*, JitContext*, uint64_t>());
        inv->set_arg(0, dest);
        inv->set_arg(1, s.ctxPtr);
        inv->set_arg(2, ip);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);

        s.slotTypes.push_back(SlotType::BOXED);
        s.stackDepth++;
        return true;
    }

    // The store consumes the value, as in the interpreter.
    bool emitSetStaticOp(JitEmissionState& s)
    {
        auto& cc = s.cc;
        const int slot = s.stackDepth - 1;
        const SlotType type = topType(s);
        Gp newValue = emitGetBoxedValueAddr(s, slot, type);
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_set_static),
                  FuncSignature::build<int64_t, JitContext*, const value::Value*, uint64_t>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, newValue);
        inv->set_arg(2, ip);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);

        if (isBoxedSlotType(type))
        {
            emitValueDestroy(s, slot);
        }
        popType(s);
        s.stackDepth--;
        return true;
    }
}
