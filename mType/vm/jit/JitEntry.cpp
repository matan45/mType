#include "JitEntry.hpp"

#include <cstdint>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    namespace
    {
        // Where there is no x86 code: traces miss the calls inside of it.
        void enterWithoutPlaces(JitContext* context, JitFunction code, const void* const** returnSlot)
        {
            *returnSlot = nullptr;
            code(context);
        }
    }

    JitEntry makeJitEntry(JitRuntime& runtime)
    {
        CodeHolder holder;
        if (holder.init(runtime.environment()) != Error::kOk) return enterWithoutPlaces;
        Assembler a(&holder);

        // The context stays in the register it arrives in.
#ifdef _WIN32
        const Gp code = rdx;
        const Gp returnSlot = r8;
        constexpr std::int32_t frameBytes = 32 + 8;  // the callee's home area
#else
        const Gp code = rsi;
        const Gp returnSlot = rdx;
        constexpr std::int32_t frameBytes = 8;
#endif
        a.sub(rsp, frameBytes);
        a.lea(rax, ptr(rsp, -8));  // where the call puts the return address
        a.mov(ptr(returnSlot), rax);
        a.call(code);
        a.add(rsp, frameBytes);
        a.ret();

        JitEntry entry = nullptr;
        return runtime.add(&entry, &holder) == Error::kOk ? entry : enterWithoutPlaces;
    }
}
