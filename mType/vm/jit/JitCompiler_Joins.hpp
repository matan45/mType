#pragma once
#include <cstddef>
#include <cstdint>
#include "JitEmissionState.hpp"

namespace vm::jit
{
    // The emitters walk the bytecode from top to bottom and keep a model of
    // the operand stack (depth, type per slot) and of the locals' types. The
    // model follows the instruction order, not the control flow, so it is only
    // right where the previous instruction falls through. These functions keep
    // it right elsewhere: a jump records the model for its target, code after
    // an unconditional jump, return or throw is not emitted until a recorded
    // target is reached, and where ways meet they are brought to one
    // representation (a raw primitive on all of them, or a boxed Value).

    // Call before emitting a branch to `target`, with the model as it is on
    // the taken path. May emit code that boxes a slot.
    void noteJump(JitEmissionState& s, size_t target);

    // The same for JUMP_IF_FALSE_OR_POP / JUMP_IF_TRUE_OR_POP, before the pop:
    // the taken path keeps the condition, a bool in stackBase, as the value.
    void noteShortCircuitJump(JitEmissionState& s, size_t target);

    // Call for an instruction that has a label. Merges the recorded jumps with
    // the path that falls through and binds the label. False when no path
    // leads here: the instruction is not emitted.
    bool bindJoin(JitEmissionState& s, size_t ip, const asmjit::Label& label);

    // Call after the last instruction of a function, a loop or an inlined
    // callee. Refuses the compile when a label was bound for a jump that never
    // came: asmjit crashes on code that nothing reaches when that code jumps
    // back into code that is reached.
    void finishJoins(JitEmissionState& s);

    // Targets of jumps that go back in the bytecode, not only of JUMP_BACK:
    // these can be reached from code that is emitted later. A jump that no path
    // from `entry` leads to does not count: it is not emitted. In
    // `for (...) { return x; }` that is the jump to the step of the loop.
    // The handlers in `handlers` are entries as well.
    std::unordered_set<size_t> collectBackwardTargets(
        const bytecode::BytecodeProgram& program, size_t entry, size_t startOffset, size_t endOffset,
        const std::set<size_t>& handlers = {});

    // An instruction being emitted can enter the handler at `handler`, which
    // comes later: with the exception as the only operand and the locals as
    // they are now.
    void noteHandlerEntry(JitEmissionState& s, size_t handler);

    // Call after the last instruction. The compile runs again when a handler
    // that was entered has loops.
    void finishHandlers(JitEmissionState& s, size_t entry, size_t startOffset, size_t endOffset);

    // The compile has to run again with the boxed operand stack.
    void requestBoxedMode(JitEmissionState& s);
}
