#include "IntegrationTestSuite.hpp"
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <asmjit/x86.h>
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueType.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/JitFrameExtent.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-745: a compiled frame used to initialise and clean at least 352 slots on
// every call. It has the slots its code uses now, so a wrong count would let
// the code write outside its frame.
namespace tests::testSuite
{
    using namespace testFramework;
    using vm::jit::JitFrameExtent;

    namespace
    {
        void require(bool cond, const std::string& msg)
        {
            if (!cond) throw std::runtime_error(msg);
        }

        constexpr int32_t kValueSize = static_cast<int32_t>(sizeof(value::Value));

        struct Bases
        {
            asmjit::x86::Gp locals;
            asmjit::x86::Gp operands;
            asmjit::x86::Gp boxed;
        };

        using Body = std::function<void(asmjit::x86::Compiler&, JitFrameExtent&, const Bases&)>;

        // A function with two locals and three operand slots around `body`.
        // It returns its local count * 1000 + its operand count.
        class SmallFrame
        {
        public:
            explicit SmallFrame(const Body& body)
                : cc((code.init(runtime.environment()), &code)), extent(2, sizeof(value::Value))
            {
                cc.add_func(asmjit::FuncSignature::build<int64_t>());
                Bases bases{area(32 * kValueSize, &JitFrameExtent::setLocals),
                            area(32 * 8, &JitFrameExtent::setOperands),
                            area(32 * kValueSize, &JitFrameExtent::setBoxed)};
                const asmjit::x86::Gp locals = cc.new_gp64();
                const asmjit::x86::Gp operands = cc.new_gp64();
                extent.loadLocalCount(cc, locals);
                extent.loadOperandCount(cc, operands);
                body(cc, extent, bases);
                cc.imul(locals, locals, 1000);
                cc.add(locals, operands);
                cc.ret(locals);
                fits = extent.finish(cc, 3);
                cc.end_func();
            }

            int64_t run()
            {
                int64_t (*function)() = nullptr;
                require(cc.finalize() == asmjit::Error::kOk && runtime.add(&function, &code) == asmjit::Error::kOk,
                        "the frame should assemble");
                return function();
            }

            bool fits = false;

        private:
            asmjit::x86::Gp area(int32_t bytes,
                                 void (JitFrameExtent::*set)(const asmjit::x86::Mem&, const asmjit::x86::Gp&))
            {
                const asmjit::x86::Mem memory = cc.new_stack(static_cast<uint32_t>(bytes), 8);
                const asmjit::x86::Gp base = cc.new_gp64();
                cc.lea(base, memory);
                (extent.*set)(memory, base);
                return base;
            }

            asmjit::JitRuntime runtime;
            asmjit::CodeHolder code;
            asmjit::x86::Compiler cc;
            JitFrameExtent extent;
        };

        void checkFrameFits()
        {
            using namespace asmjit::x86;
            SmallFrame lastSlots([](Compiler& cc, JitFrameExtent&, const Bases& at) {
                cc.mov(qword_ptr(at.locals, kValueSize + 8), 1);
                cc.mov(qword_ptr(at.operands, 2 * 8), 1);
                cc.mov(qword_ptr(at.boxed, 2 * kValueSize + 8), 1);
            });
            require(lastSlots.fits, "the last slot of each area belongs to the frame");
            require(lastSlots.run() == 2003, "the counts should be 2 locals and 3 operands");

            SmallFrame inlined([](Compiler& cc, JitFrameExtent& extent, const Bases& at) {
                extent.useLocals(5);
                extent.useLocals(4);
                cc.mov(qword_ptr(at.locals, 4 * kValueSize), 1);
            });
            require(inlined.fits, "an inlined callee's locals belong to the frame");
            require(inlined.run() == 5003, "the locals should reach to the end of the inlined callee's");
        }

        void checkEscapesAreRefused()
        {
            using namespace asmjit::x86;
            const auto refuses = [](const std::string& what, const Body& body) {
                require(!SmallFrame(body).fits, what + " should be refused");
            };
            refuses("a local past the end", [](Compiler& cc, JitFrameExtent&, const Bases& at) {
                cc.mov(qword_ptr(at.locals, 2 * kValueSize), 1);
            });
            refuses("an operand past the end", [](Compiler& cc, JitFrameExtent&, const Bases& at) {
                cc.mov(qword_ptr(at.operands, 3 * 8), 1);
            });
            refuses("a floating point read past the end", [](Compiler& cc, JitFrameExtent&, const Bases& at) {
                cc.movsd(cc.new_xmm(), qword_ptr(at.operands, 3 * 8));
            });
            refuses("the address of a boxed slot past the end", [](Compiler& cc, JitFrameExtent&, const Bases& at) {
                cc.lea(cc.new_gp64(), ptr(at.boxed, 3 * kValueSize));
            });
            refuses("a slot before the first", [](Compiler& cc, JitFrameExtent&, const Bases& at) {
                cc.mov(qword_ptr(at.operands, -8), 1);
            });
            refuses("a slot picked at run time", [](Compiler& cc, JitFrameExtent&, const Bases& at) {
                const Gp index = cc.new_gp64();
                cc.mov(index, 0);
                cc.mov(qword_ptr(at.operands, index, 3), 1);
            });
        }

        // The output test would pass without them being compiled.
        void checkDeepCallersCompile(services::ScriptInterpreter& interp, const std::string& script)
        {
            interp.runScript(script);
            const auto vm = interp.getVM();
            if (!vm->isJitEnabled()) return;  // the --no-jit pass: running the script is the check
            const auto* cache = vm->getJitCodeCache();
            require(cache != nullptr, "the JIT is on but there is no code cache");
            for (const char* name : {"deep/Cell,int", "pick/Cell,int", "Cell::risky/int", "Wide::sum/int,int,int"})
                require(cache->contains(vm->getProgram()->id(), name), std::string(name) + " should be JIT-compiled");
        }
    }

    void IntegrationTestSuite::setupMyt745Tests()
    {
        const std::string frameExtent = passPath + "inlining/myt745FrameExtent.mt";
        addOutputVerificationTest("MYT-745 Frames Of Different Depths", frameExtent);
        addMtcRoundTripTest("MYT-745 Frames Of Different Depths (.mtc)", frameExtent);
        addInterpreterCallbackTest("MYT-745 Frames Of Different Depths Are Compiled", "",
            [frameExtent](services::ScriptInterpreter& interp) { checkDeepCallersCompile(interp, frameExtent); });
        addCallbackTest("MYT-745 A Frame Has The Slots Its Code Uses", "",
                        [](services::ScriptAPI&) { checkFrameFits(); });
        addCallbackTest("MYT-745 Code That Leaves Its Frame Is Refused", "",
                        [](services::ScriptAPI&) { checkEscapesAreRefused(); });
    }
}
