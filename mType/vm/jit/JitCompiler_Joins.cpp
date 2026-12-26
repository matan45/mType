#include "JitCompiler_Joins.hpp"
#include <asmjit/x86.h>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include "../bytecode/BytecodeProgram.hpp"
#include "../bytecode/OpCode.hpp"

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    namespace
    {
        uint64_t g_inconsistentJoins = 0;

        JoinKey joinKey(const JitEmissionState& s, size_t ip)
        {
            return {s.inlineStack.size(), ip};
        }

        bool hasJoinLabel(const JitEmissionState& s, size_t target)
        {
            const auto& labels = s.inlineStack.empty() ? s.labels
                                                       : s.inlineStack.back().localJumpLabels;
            return labels.find(target) != labels.end();
        }

        bool isBackwardTarget(const JitEmissionState& s, size_t ip)
        {
            const auto& targets = s.inlineStack.empty() ? s.backwardTargets
                                                        : s.inlineStack.back().backwardTargets;
            return targets.find(ip) != targets.end();
        }

        void refuseInconsistentJoin(JitEmissionState& s)
        {
            ++g_inconsistentJoins;
            s.compileFailed = true;
            assert(!"JIT: the ways to a join disagree about the operand stack depth, or there is none");
        }

        int distanceFromTop(size_t slotCount, size_t slot)
        {
            return static_cast<int>(slotCount - 1 - slot);
        }

        void requireBoxed(JitEmissionState& s, const JoinKey& key, int fromTop)
        {
            if (!s.usesBoxedTypes)
            {
                requestBoxedMode(s);
                return;
            }
            if (!s.joinFacts)
            {
                s.compileFailed = true;
                return;
            }
            if (s.joinFacts->boxedSlots.insert({key, fromTop}).second)
                s.joinFacts->changed = true;
        }

        // Boxes the slots of the current path that an earlier emission found
        // to be boxed on another path to `key`.
        void applyBoxedFacts(JitEmissionState& s, const JoinKey& key, std::vector<SlotType>& types, bool emitCode)
        {
            if (!s.joinFacts || s.joinFacts->boxedSlots.empty() || !s.usesBoxedTypes) return;
            for (size_t i = 0; i < types.size(); ++i)
            {
                if (!s.joinFacts->boxedSlots.count({key, distanceFromTop(types.size(), i)})) continue;
                if (emitCode && !isBoxedSlotType(types[i])) emitBoxInPlace(s, static_cast<int>(i), types[i]);
                types[i] = SlotType::BOXED;
            }
        }

        // `merged` holds what the other paths to `key` left; `current` is
        // this path, which is still being emitted. A raw slot of this path is
        // boxed here; a raw slot of the others needs another emission.
        void mergeSlots(JitEmissionState& s, const JoinKey& key, std::vector<SlotType>& merged,
                        const std::vector<SlotType>& current)
        {
            for (size_t i = 0; i < merged.size() && !s.compileFailed; ++i)
            {
                if (merged[i] == current[i]) continue;
                if (!isBoxedSlotType(merged[i])) requireBoxed(s, key, distanceFromTop(merged.size(), i));
                if (s.compileFailed) return;
                if (!isBoxedSlotType(current[i])) emitBoxInPlace(s, static_cast<int>(i), current[i]);
                merged[i] = SlotType::BOXED;
            }
        }

        // A local that is live at the join was stored on every path to it with
        // a value of its declared type, so paths differ in how they know it
        // (a raw int here, a boxed Value that holds one there), or the slot is
        // dead. The frame keeps a Value per local in boxed mode, so BOXED is
        // right for both. In unboxed mode every local is a primitive of its
        // declared type and a difference means a dead slot.
        void mergeLocals(const JitEmissionState& s, std::unordered_map<size_t, SlotType>& merged,
                         const std::unordered_map<size_t, SlotType>& current)
        {
            for (auto& [slot, type] : merged)
            {
                auto it = current.find(slot);
                if (s.usesBoxedTypes && (it == current.end() || it->second != type)) type = SlotType::BOXED;
            }
            for (const auto& [slot, type] : current)
                merged.try_emplace(slot, s.usesBoxedTypes ? SlotType::BOXED : type);
        }

        // A jump back to a label that is already bound: the code there relies
        // on the model it was bound with.
        void checkBackwardJump(JitEmissionState& s, const JoinKey& key)
        {
            auto it = s.boundJoins.find(key);
            if (it == s.boundJoins.end()) return;
            if (it->second.size() != s.slotTypes.size())
            {
                refuseInconsistentJoin(s);
                return;
            }
            for (size_t i = 0; i < s.slotTypes.size() && !s.compileFailed; ++i)
            {
                const SlotType bound = it->second[i];
                if (bound == s.slotTypes[i]) continue;
                if (bound != SlotType::BOXED)
                    requireBoxed(s, key, distanceFromTop(s.slotTypes.size(), i));
                else if (!isBoxedSlotType(s.slotTypes[i]))
                    emitBoxInPlace(s, static_cast<int>(i), s.slotTypes[i]);
            }
        }

        // `a && b`, the end of `b`: the jumps left a bool in stackBase, so a
        // boxed `b` is unboxed rather than every jump boxing its condition.
        void unboxBoolOperand(JitEmissionState& s)
        {
            if (s.slotTypes.empty()) return;
            const SlotType type = s.slotTypes.back();
            if (isBoxedSlotType(type)) emitEnsureUnboxed(s, s.stackDepth - 1, type, SlotType::BOOL);
            s.slotTypes.back() = SlotType::BOOL;
        }

        void mergeFallThrough(JitEmissionState& s, const JoinKey& key, JitJoinState& join)
        {
            if (join.stackDepth != s.stackDepth || join.slotTypes.size() != s.slotTypes.size())
            {
                refuseInconsistentJoin(s);
                return;
            }
            if (join.boolOnTop) unboxBoolOperand(s);
            mergeSlots(s, key, join.slotTypes, s.slotTypes);
            mergeLocals(s, join.localTypes, s.localTypes);
            s.slotTypes = std::move(join.slotTypes);
            s.localTypes = std::move(join.localTypes);
        }

        void recordForwardJump(JitEmissionState& s, const JoinKey& key, bool boolOnTop)
        {
            auto types = s.slotTypes;
            applyBoxedFacts(s, key, types, true);
            auto [it, first] = s.pendingJoins.try_emplace(key);
            JitJoinState& join = it->second;
            if (first)
            {
                join = {s.stackDepth, std::move(types), s.localTypes, boolOnTop};
                return;
            }
            if (join.stackDepth != s.stackDepth || join.slotTypes.size() != types.size())
            {
                refuseInconsistentJoin(s);
                return;
            }
            mergeSlots(s, key, join.slotTypes, types);
            mergeLocals(s, join.localTypes, s.localTypes);
            join.boolOnTop = join.boolOnTop && boolOnTop;
        }

        void recordJump(JitEmissionState& s, size_t target, bool boolOnTop)
        {
            // A target without a label is outside the compiled range: the jump
            // leaves an OSR loop.
            if (s.compileFailed || !hasJoinLabel(s, target)) return;
            const JoinKey key = joinKey(s, target);
            if (target <= s.currentIP)
            {
                checkBackwardJump(s, key);
                s.awaitedJumps.erase(key);
            }
            else
            {
                recordForwardJump(s, key, boolOnTop);
            }
        }

        std::optional<size_t> jumpTarget(const bytecode::BytecodeProgram::Instruction& instr)
        {
            switch (instr.opcode)
            {
                case OpCode::JUMP:
                case OpCode::JUMP_BACK:
                case OpCode::JUMP_IF_FALSE:
                case OpCode::JUMP_IF_TRUE:
                case OpCode::JUMP_IF_NULL:
                case OpCode::JUMP_IF_FALSE_OR_POP:
                case OpCode::JUMP_IF_TRUE_OR_POP:
                    if (instr.hasOperands()) return static_cast<size_t>(instr.inlineOperands[0]);
                    return std::nullopt;
                default:
                    return std::nullopt;
            }
        }

        // The instructions after which the emitters set `unreachable`.
        bool endsPath(OpCode opcode)
        {
            return opcode == OpCode::JUMP || opcode == OpCode::JUMP_BACK || opcode == OpCode::RETURN ||
                   opcode == OpCode::RETURN_VALUE || opcode == OpCode::THROW || opcode == OpCode::RETHROW;
        }

        // Which instructions of [startOffset, endOffset) a path from one of
        // `open` leads to; the emitters emit exactly these.
        std::vector<bool> reachableFrom(const bytecode::BytecodeProgram& program, std::vector<size_t> open,
                                        size_t startOffset, size_t endOffset)
        {
            std::vector<bool> reached(endOffset - startOffset, false);
            while (!open.empty())
            {
                size_t ip = open.back();
                open.pop_back();
                while (ip >= startOffset && ip < endOffset && !reached[ip - startOffset])
                {
                    reached[ip - startOffset] = true;
                    const auto& instr = program.getInstruction(ip);
                    if (const auto target = jumpTarget(instr)) open.push_back(*target);
                    if (endsPath(instr.opcode)) break;
                    ++ip;
                }
            }
            return reached;
        }
    }

    uint64_t inconsistentJoinCount()
    {
        return g_inconsistentJoins;
    }

    void requestBoxedMode(JitEmissionState& s)
    {
        s.compileFailed = true;
        if (!s.joinFacts || s.usesBoxedTypes) return;
        s.joinFacts->needsBoxedMode = true;
        s.joinFacts->changed = true;
    }

    void noteJump(JitEmissionState& s, size_t target)
    {
        recordJump(s, target, false);
    }

    void noteShortCircuitJump(JitEmissionState& s, size_t target)
    {
        if (s.slotTypes.empty()) return;
        // Whatever the condition is typed as, emitOperandPayload has left it in
        // stackBase, where the target reads it.
        const SlotType condition = std::exchange(s.slotTypes.back(), SlotType::BOOL);
        recordJump(s, target, true);
        s.slotTypes.back() = condition;
    }

    bool bindJoin(JitEmissionState& s, size_t ip, const Label& label)
    {
        const JoinKey key = joinKey(s, ip);
        const bool fallsThrough = !s.unreachable;
        const bool backward = isBackwardTarget(s, ip);
        auto it = s.pendingJoins.find(key);
        if (it == s.pendingJoins.end() && !fallsThrough && !backward) return false;

        if (it != s.pendingJoins.end())
        {
            JitJoinState join = std::move(it->second);
            s.pendingJoins.erase(it);
            if (fallsThrough)
            {
                mergeFallThrough(s, key, join);
            }
            else
            {
                s.stackDepth = join.stackDepth;
                s.slotTypes = std::move(join.slotTypes);
                s.localTypes = std::move(join.localTypes);
            }
        }
        else if (!fallsThrough)
        {
            // Only later code jumps here (the step of a `for` loop, a
            // `default` body before the other cases). It is a statement of the
            // same block as the code above, so the model is still that block's.
            s.awaitedJumps.insert(key);
        }
        s.unreachable = false;

        applyBoxedFacts(s, key, s.slotTypes, fallsThrough);
        if (fallsThrough) flushAllHints(s);
        s.cc.bind(label);
        invalidateAllHints(s);
        if (backward) s.boundJoins[key] = s.slotTypes;
        // A length read above holds on one way to the join only: the body of a
        // loop can give the variable another array.
        s.arrayInfoCache.clear();
        return true;
    }

    void finishJoins(JitEmissionState& s)
    {
        const size_t depth = s.inlineStack.size();
        const auto first = s.awaitedJumps.lower_bound({depth, 0});
        if (!s.compileFailed && first != s.awaitedJumps.end() && first->first == depth)
            refuseInconsistentJoin(s);
    }

    void noteHandlerEntry(JitEmissionState& s, size_t handler)
    {
        if (s.compileFailed) return;
        std::unordered_map<size_t, SlotType> locals;
        for (const auto& [slot, type] : s.localTypes)
        {
            if (slot < s.localCount) locals.emplace(slot, type);
        }
        const auto [it, first] = s.pendingJoins.try_emplace(JoinKey{0, handler});
        if (first)
            it->second = {1, {SlotType::BOXED}, std::move(locals), false};
        else
            mergeLocals(s, it->second.localTypes, locals);
        if (s.joinFacts) s.joinFacts->enteredHandlers.insert(handler);
    }

    void finishHandlers(JitEmissionState& s, size_t entry, size_t startOffset, size_t endOffset)
    {
        if (!s.joinFacts || s.joinFacts->enteredHandlers.empty()) return;
        if (collectBackwardTargets(s.program, entry, startOffset, endOffset, s.joinFacts->enteredHandlers)
            != s.backwardTargets)
            s.joinFacts->changed = true;
    }

    std::unordered_set<size_t> collectBackwardTargets(
        const bytecode::BytecodeProgram& program, size_t entry, size_t startOffset, size_t endOffset,
        const std::set<size_t>& handlers)
    {
        std::vector<size_t> entries(handlers.begin(), handlers.end());
        entries.push_back(entry);
        const auto reached = reachableFrom(program, std::move(entries), startOffset, endOffset);
        std::unordered_set<size_t> targets;
        for (size_t ip = startOffset; ip < endOffset; ++ip)
        {
            if (!reached[ip - startOffset]) continue;
            const auto target = jumpTarget(program.getInstruction(ip));
            if (target && *target <= ip) targets.insert(*target);
        }
        return targets;
    }
}
