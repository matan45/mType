#include "JitEmissionState.hpp"
#include "JitCodeCache.hpp"
#include "JitPlaceNotes.hpp"
#include "../runtime/utils/NativeStack.hpp"
#include <asmjit/x86.h>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    namespace
    {
        // The smallest page of the supported systems: with larger pages some
        // are touched more than once.
        constexpr uint32_t PAGE_BYTES = 4096;

        // Touches the pages of a frame larger than a page in order, from the
        // top. The stack grows when the guard page below it is touched, and an
        // access past that page ends the process: a frame of 22 KB that first
        // used its low end did. C++ compilers do the same (__chkstk).
        //
        // It stands between the function's label and its prologue, so every
        // way in runs it (the VM, a helper, a self call), and before anything
        // of the frame is used: the prologue saves xmm registers at the low
        // end. final_stack_size() counts the registers it pushes.
        Error emitStackProbe(Compiler& cc, FuncNode* func)
        {
            const uint32_t frameBytes = func->frame().final_stack_size();
            // A call from the frame stores its return address below it.
            if (frameBytes + sizeof(void*) <= PAGE_BYTES) return Error::kOk;

            cc.set_cursor(func);
            for (uint32_t offset = PAGE_BYTES; offset < frameBytes; offset += PAGE_BYTES)
                ASMJIT_PROPAGATE(cc.test(dword_ptr(rsp, -static_cast<int32_t>(offset)), eax));
            return cc.test(dword_ptr(rsp, -static_cast<int32_t>(frameBytes)), eax);
        }

        // Compiler::finalize() in its two halves. Between them the registers
        // are allocated, so the size of the frame is known, and the code is
        // not written yet.
        Error assemble(Compiler& cc, CodeHolder& code)
        {
            Assembler assembler(&code);
            assembler.add_encoding_options(cc.encoding_options());
            assembler.add_diagnostic_options(cc.diagnostic_options());
            return cc.serialize_to(&assembler);
        }

        OSRBailoutReason reportFailure(const char* step, const std::string& key, Error error)
        {
            std::cerr << "[JIT] " << step << " failed for '" << key << "': "
                      << DebugUtils::error_as_string(error) << "\n";
            return OSRBailoutReason::FINALIZE_FAILURE;
        }
    }

    OSRBailoutReason finalizeAndStore(Compiler& cc, CodeHolder& code, FuncNode* func,
                                      JitCodeCache& codeCache, uint32_t programId, const std::string& key)
    {
        Error error = cc.run_passes();
        if (error == Error::kOk)
        {
            if (func->frame().final_stack_size() > vm::runtime::utils::nativeStack::kMaxJitFrame)
                return OSRBailoutReason::FRAME_TOO_LARGE;
            error = emitStackProbe(cc, func);
        }
        CallSiteCollector callSites;
        if (error == Error::kOk) error = callSites.labelCalls(cc);
        if (error == Error::kOk) error = assemble(cc, code);
        if (error != Error::kOk) return reportFailure("finalize", key, error);
        JitCallSites sites = callSites.collect(cc, code);

        JitFunction fn = nullptr;
        error = codeCache.getRuntime().add(&fn, &code);
        if (error != Error::kOk) return reportFailure("runtime add", key, error);

        codeCache.store(programId, key, fn, std::move(sites));
        return OSRBailoutReason::NONE;
    }
}
