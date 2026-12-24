#include "JitCompiler_Joins.hpp"
#include <asmjit/x86.h>
#include <cassert>
#include <cstddef>
#include <cstdint>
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
            assert(!"JIT: the ways to a join disagree about the operand stack depth");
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

        void boxSlotInPlace(JitEmissionState& s, size_t slot, SlotType type)
        {
            Gp dest = s.cc.new_gp64();
            s.cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(slot * JitEmissionState::VALUE_SIZE)));
            emitBox(s, dest, static_cast<int>(slot), type);
        }

        // Boxes the slots of the current path that an earlier emission found
        // to be boxed on another path to `key`.
        void applyBoxedFacts(JitEmissionState& s, const JoinKey& key, std::vector<SlotType>& types, bool emitCode)
        {
            if (!s.joinFacts || s.joinFacts->boxedSlots.empty() || !s.usesBoxedTypes) return;
            for (size_t i = 0; i < types.size(); ++i)
            {
                if (!s.joinFacts->boxedSlots.count({key, distanceFromTop(types.size(), i)})) continue;
                if (emitCode && !isBoxedSlotType(types[i])) boxSlotInPlace(s, i, types[i]);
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
                if (!isBoxedSlotType(current[i])) boxSlotInPlace(s, i, current[i]);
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
                    boxSlotInPlace(s, i, s.slotTypes[i]);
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
            if (target <= s.currentIP)
                checkBackwardJump(s, joinKey(s, target));
            else
                recordForwardJump(s, joinKey(s, target), boolOnTop);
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
        // Otherwise only later code jumps here (the step of a `for` loop, a
        // `default` body before the other cases). It is a statement of the
        // same block as the code above, so the model is still that block's.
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

    std::unordered_set<size_t> collectBackwardTargets(
        const bytecode::BytecodeProgram& program, size_t startOffset, size_t endOffset)
    {
        std::unordered_set<size_t> targets;
        for (size_t ip = startOffset; ip < endOffset; ++ip)
        {
            const auto& instr = program.getInstruction(ip);
            switch (instr.opcode)
            {
                case OpCode::JUMP:
                case OpCode::JUMP_BACK:
                case OpCode::JUMP_IF_FALSE:
                case OpCode::JUMP_IF_TRUE:
                case OpCode::JUMP_IF_NULL:
                case OpCode::JUMP_IF_FALSE_OR_POP:
                case OpCode::JUMP_IF_TRUE_OR_POP:
                    if (instr.hasOperands() && instr.inlineOperands[0] <= ip)
                        targets.insert(instr.inlineOperands[0]);
                    break;
                default:
                    break;
            }
        }
        return targets;
    }
}
