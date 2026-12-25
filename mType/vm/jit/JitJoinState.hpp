#pragma once
#include <cstddef>
#include <cstdint>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>
#include "SlotType.hpp"

namespace vm::jit
{
    // Where control flow joins inside one compile: the number of active inline
    // frames (an inlined callee has its own instruction range) and the
    // bytecode offset of the join.
    using JoinKey = std::pair<size_t, size_t>;

    // What the jumps to one offset left on the operand stack and in the
    // locals, merged over all of them.
    struct JitJoinState
    {
        int stackDepth = 0;
        std::vector<SlotType> slotTypes;
        std::unordered_map<size_t, SlotType> localTypes;
        // Only `&&` / `||` jumps arrived so far: the stack top is a bool in
        // stackBase, and so is the right operand that falls through.
        bool boolOnTop = false;
    };

    // What one emission learned that an earlier part of it needed to know. A
    // jump is emitted before the other ways to its target are, so the first
    // emission keeps a raw stack top raw; when another way brings a boxed
    // value, the slot is recorded here and the compile runs again, now boxing
    // it before every jump. The facts only grow, so the repetition ends.
    struct JitJoinFacts
    {
        // (join, distance of the slot from the stack top): boxed on all ways.
        std::set<std::pair<JoinKey, int>> boxedSlots;
        // The compile needs the boxed operand stack (null, or two kinds of
        // primitive in one slot) although no opcode in its range says so.
        bool needsBoxedMode = false;
        // The handlers that an instruction can enter; the loops in them are
        // known once they are.
        std::set<size_t> enteredHandlers;
        // This emission added a fact: its code is discarded.
        bool changed = false;
    };

    // Joins whose ways disagreed about the stack depth, which valid bytecode
    // never does, and labels that were bound although no way leads there. Such
    // a compile is refused; the test runner fails when the count is not 0.
    uint64_t inconsistentJoinCount();
}
