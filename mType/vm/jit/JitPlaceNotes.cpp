#include "JitPlaceNotes.hpp"

#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    namespace
    {
        const JitPlaceNote* newNote(Compiler& cc, std::size_t instruction, const InlineFrame* body)
        {
            JitPlaceNote note{instruction, bytecode::INVALID_FN_HANDLE, nullptr};
            if (body)
            {
                note.inlined = body->calleeName;
                note.inlinedAt = body->calledAt;
            }
            return cc._builder_arena.new_oneshot<JitPlaceNote>(note);
        }

        struct NotedCall
        {
            InvokeNode* node;
            const JitPlaceNote* note;
            Label returnsTo;
            bool isRecursive;
        };

        std::vector<NotedCall> notedCalls(const Compiler& cc)
        {
            std::vector<NotedCall> calls;
            for (BaseNode* node = cc.first_node(); node; node = node->next())
            {
                if (!node->is_invoke()) continue;
                const auto* note = node->user_data_as_ptr<const JitPlaceNote>();
                // Only a function's call of itself goes to a label.
                if (note) calls.push_back({node->as<InvokeNode>(), note, Label(), node->as<InvokeNode>()->target().is_label()});
            }
            return calls;
        }

        // From a frame's return address to that of a call it makes: what the
        // prologue takes and the address the call pushes.
        std::size_t frameBytesOf(const Compiler& cc)
        {
            for (const BaseNode* node = cc.first_node(); node; node = node->next())
            {
                if (!node->is_func()) continue;
                const FuncFrame& frame = node->as<FuncNode>()->frame();
                return frame.has_dynamic_alignment() ? 0 : frame.sa_offset_from_sp();
            }
            return 0;
        }

        class PlaceTable
        {
        public:
            std::uint32_t indexOf(const JitPlaceNote* note)
            {
                const auto known = indices.find(note);
                if (known != indices.end()) return known->second;
                JitCallSites::Place place{note->instruction, note->inlined, 0};
                if (note->inlinedAt) place.inlinedAt = indexOf(note->inlinedAt);
                places.push_back(place);
                const auto index = static_cast<std::uint32_t>(places.size() - 1);
                indices.emplace(note, index);
                return index;
            }

            std::vector<JitCallSites::Place> places;

        private:
            std::unordered_map<const JitPlaceNote*, std::uint32_t> indices;
        };
    }

    void noteInlinedCallee(JitEmissionState& s)
    {
        const std::size_t depth = s.inlineStack.size();
        InlineFrame& callee = s.inlineStack.back();
        callee.calledAt = newNote(s.cc, s.currentIP, depth > 1 ? &s.inlineStack[depth - 2] : nullptr);
        callee.calleeName = bytecode::FunctionNameHandle{jitFrameNameId(s.program, callee.calleeMeta)};
    }

    void notePlaceOfCalls(JitEmissionState& s, const BaseNode* before, std::size_t instruction)
    {
        const JitPlaceNote* note = nullptr;
        for (const BaseNode* at = before; at != s.cc.cursor();)
        {
            BaseNode* node = at->next();
            at = node;
            if (!node->is_invoke() || node->user_data_as_ptr<const JitPlaceNote>()) continue;
            if (!note) note = newNote(s.cc, instruction, s.inlineStack.empty() ? nullptr : &s.inlineStack.back());
            node->set_user_data_as_ptr(const_cast<JitPlaceNote*>(note));
        }
    }

    Error finalizeWithCallSites(Compiler& cc, const CodeHolder& code, JitCallSites& sites)
    {
        ASMJIT_PROPAGATE(cc.run_passes());
        // Only now: register allocation drops the calls nothing can reach. The
        // labels do not change the code any more, and stand right behind the
        // call, before the moves that take its result.
        auto calls = notedCalls(cc);
        for (auto& call : calls)
        {
            call.returnsTo = cc.new_label();
            cc.set_cursor(call.node);
            ASMJIT_PROPAGATE(cc.bind(call.returnsTo));
        }
        Assembler assembler(cc.code());
        assembler.add_encoding_options(cc.encoding_options());
        assembler.add_diagnostic_options(cc.diagnostic_options());
        ASMJIT_PROPAGATE(cc.serialize_to(&assembler));

        PlaceTable table;
        std::vector<JitCallSites::Call> collected;
        collected.reserve(calls.size());
        for (const auto& call : calls)
        {
            collected.push_back({static_cast<std::uint32_t>(code.label_offset(call.returnsTo)),
                                 table.indexOf(call.note), call.isRecursive});
        }
        sites = JitCallSites(std::move(table.places), std::move(collected), frameBytesOf(cc));
        return Error::kOk;
    }
}
