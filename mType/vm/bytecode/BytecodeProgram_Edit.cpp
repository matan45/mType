#include "BytecodeProgram.hpp"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <vector>

namespace vm::bytecode
{
    // MYT-198: lazy build of the fusion-unsafe set. Duplicates
    // JumpTargetTracker's logic in miniature to avoid a circular include from
    // bytecode/ into optimization/analysis/ (the tracker already depends on
    // BytecodeProgram). Keep the two in sync if new control-flow opcodes land.
    void BytecodeProgram::buildFusionUnsafeTargets() const {
        // An out-of-range target (a malformed jump) is no instruction
        // offset, so no fusion can start there: markFusionUnsafe drops it.
        fusionUnsafeTargets.assign(instructions.size() + 1, 0);

        for (size_t i = 0; i < instructions.size(); ++i) {
            const auto& instr = instructions[i];

            switch (instr.opcode) {
                case OpCode::JUMP:
                case OpCode::JUMP_IF_FALSE:
                case OpCode::JUMP_IF_TRUE:
                case OpCode::JUMP_IF_NULL:
                case OpCode::JUMP_BACK:
                case OpCode::JUMP_IF_FALSE_OR_POP:
                case OpCode::JUMP_IF_TRUE_OR_POP:
                    if (instr.hasOperands()) {
                        markFusionUnsafe(instr.inlineOperands[0]);
                    }
                    break;

                case OpCode::SWITCH_STRING:
                    if (instr.numOperands() >= 2) {
                        markFusionUnsafe(instr.inlineOperands[0]);
                        const size_t caseCount = static_cast<size_t>(instr.inlineOperands[1]);
                        for (size_t c = 0; c < caseCount; ++c) {
                            const size_t targetOperand = 3 + c * 2;
                            if (targetOperand < instr.numOperands()) {
                                markFusionUnsafe(
                                    static_cast<size_t>(instr.operandAt(targetOperand)));
                            }
                        }
                    }
                    break;

                case OpCode::TRY_BEGIN:
                case OpCode::CATCH:
                case OpCode::FINALLY:
                    // The handler offset itself is a control-flow target, as
                    // is the jump operand (handler address) if present.
                    markFusionUnsafe(i);
                    if (instr.hasOperands()) {
                        markFusionUnsafe(instr.inlineOperands[0]);
                    }
                    break;

                case OpCode::LOOP_START:
                    markFusionUnsafe(i);
                    break;

                default:
                    break;
            }
        }

        // Function entry points are reachable via CALL / CALL_FAST / CALL_METHOD
        // dispatch — the VM sets instructionPointer to (startOffset - 1) and the
        // loop advance lands on startOffset. Treat them as unsafe.
        for (const auto& [name, metadata] : functions) {
            markFusionUnsafe(metadata.startOffset);
        }
        markFusionUnsafe(entryPoint);

        fusionUnsafeTargetsBuilt = true;
    }

    bool BytecodeProgram::isFusionUnsafeTarget(size_t offset) const {
        if (!fusionUnsafeTargetsBuilt) {
            buildFusionUnsafeTargets();
        }
        return offset < fusionUnsafeTargets.size() && fusionUnsafeTargets[offset] != 0;
    }

    void BytecodeProgram::replaceInstructions(size_t offset, size_t count, const std::vector<Instruction>& newInstructions) {
        if (offset + count > instructions.size()) {
            throw std::out_of_range("replaceInstructions: offset + count out of range");
        }

        // MYT-368: keep FunctionMetadata.instructionCount in sync with the
        // instruction-vector mutation. Must run before the erase/insert so
        // the containing-function lookup uses pre-mutation offsets.
        shrinkContainingFunction(offset, count, newInstructions.size());

        // Capture source location BEFORE erasing the first instruction.
        SourceLocation firstInstrLocation;
        bool hasSourceLocation = false;
        if (!newInstructions.empty()) {
            auto srcLoc = getSourceLocation(offset);
            if (srcLoc != nullptr) {
                firstInstrLocation = *srcLoc;
                hasSourceLocation = true;
            }
        }

        clearSourceLocations(offset, count);

        int delta = static_cast<int>(newInstructions.size()) - static_cast<int>(count);

        // Shift later source locations BEFORE mutating the instruction vector
        // so callers don't confuse old vs new offsets.
        if (delta != 0) {
            updateSourceLocationsAfterOffset(offset + count, delta);
        }

        if (newInstructions.size() == count) {
            // Same length (most peephole rewrites): overwrite in place rather
            // than shifting the whole tail out and back.
            std::copy(newInstructions.begin(), newInstructions.end(), instructions.begin() + offset);
        } else {
            instructions.erase(instructions.begin() + offset, instructions.begin() + offset + count);
            instructions.insert(instructions.begin() + offset, newInstructions.begin(), newInstructions.end());
        }

        if (hasSourceLocation) {
            addSourceLocation(offset, firstInstrLocation.line, firstInstrLocation.column, firstInstrLocation.filename);
        }

        invalidateFusionUnsafeTargets();
    }

    void BytecodeProgram::removeInstructions(size_t offset, size_t count) {
        if (offset + count > instructions.size()) {
            throw std::out_of_range("removeInstructions: offset + count out of range");
        }

        // MYT-368: see comment in replaceInstructions.
        shrinkContainingFunction(offset, count, 0);

        clearSourceLocations(offset, count);

        int delta = -static_cast<int>(count);
        updateSourceLocationsAfterOffset(offset + count, delta);

        instructions.erase(instructions.begin() + offset, instructions.begin() + offset + count);

        invalidateFusionUnsafeTargets();
    }

    void BytecodeProgram::shrinkContainingFunction(size_t offset, size_t oldCount, size_t newCount) {
        // No-op if the range is empty — nothing to adjust.
        if (oldCount == 0 && newCount == 0) {
            return;
        }
        // MYT-626: a same-length rewrite (most peephole rewrites: a threaded
        // jump, a fused pair kept at its length) changes no function's
        // instruction count. It used to scan every function all the same.
        if (oldCount == newCount) {
            return;
        }

        // Find the functions whose body strictly contains the mutation range
        // [offset, offset + oldCount). The half-open upper bound matters:
        // a mutation at offset == startOffset + instructionCount belongs to
        // whatever lives there (typically the next function), not this one.
        //
        // Every such function shrinks, not the first one the table yields:
        // a lambda's body lies inside its enclosing function, and a class
        // imported under an alias registers each method under both names
        // (`Int::compareTo`, `MyInt::compareTo`). The one left out kept its
        // old count, so its extent ran past its last instruction, and jump
        // threading took the code behind it for part of the function.
        for (auto& [name, metadata] : functions) {
            if (metadata.isNative) {
                continue;
            }
            const size_t fnStart = metadata.startOffset;
            const size_t fnEnd   = fnStart + metadata.instructionCount;

            // A pure removal (oldCount > 0) must fall entirely inside one
            // function. A pure insertion (oldCount == 0) is anchored at
            // `offset`; treat it as belonging to the function whose
            // [start, end) covers offset (with end == offset NOT included).
            const bool startsInside = (fnStart <= offset && offset < fnEnd);
            if (!startsInside) {
                continue;
            }

            // Removal must not extend past this function's end — that would
            // straddle a boundary, which no well-formed peephole pattern
            // does. Loud failure beats silent metadata corruption.
            if (oldCount > 0 && offset + oldCount > fnEnd) {
                throw std::runtime_error(
                    "shrinkContainingFunction: mutation range [" +
                    std::to_string(offset) + ", " +
                    std::to_string(offset + oldCount) +
                    ") straddles boundary of function '" + name +
                    "' [" + std::to_string(fnStart) + ", " +
                    std::to_string(fnEnd) + "). This indicates a bug in the "
                    "optimizer pattern emitting the mutation.");
            }

            // Adjust by the signed delta. Underflow is impossible because
            // the boundary check above guarantees oldCount <= fnEnd - offset
            // <= instructionCount.
            metadata.instructionCount = metadata.instructionCount - oldCount + newCount;
            functionRangesStale = true;
        }

        // A mutation that lands outside every registered function body
        // (instructions in __script_main__, padding between functions)
        // updates nothing.
    }

    std::vector<BytecodeProgram::Instruction> BytecodeProgram::getInstructionRange(size_t start, size_t end) const {
        if (start > end || end > instructions.size()) {
            throw std::out_of_range("getInstructionRange: invalid range");
        }

        return std::vector<Instruction>(instructions.begin() + start, instructions.begin() + end);
    }

    void BytecodeProgram::updateAllJumpOffsets() {
        // Validates every jump-target operand. Called after optimization; any
        // out-of-bounds target indicates a bug in the optimizer.
        for (size_t i = 0; i < instructions.size(); ++i) {
            const auto& instr = instructions[i];

            switch (instr.opcode) {
                case OpCode::JUMP:
                case OpCode::JUMP_IF_FALSE:
                case OpCode::JUMP_IF_TRUE:
                case OpCode::JUMP_IF_NULL:
                case OpCode::JUMP_BACK:
                case OpCode::JUMP_IF_FALSE_OR_POP:
                case OpCode::JUMP_IF_TRUE_OR_POP:
                    if (instr.hasOperands()) {
                        uint32_t target = static_cast<uint32_t>(instr.inlineOperands[0]);
                        if (target >= instructions.size()) {
                            throw std::runtime_error(
                                "Invalid jump target detected in updateAllJumpOffsets(). "
                                "Opcode: " + std::string(getOpCodeName(instr.opcode)) +
                                ", Instruction offset: " + std::to_string(i) +
                                ", Jump target: " + std::to_string(target) +
                                ", Instruction count: " + std::to_string(instructions.size()) +
                                ". This indicates bytecode corruption during optimization.");
                        }
                    }
                    else {
                        throw std::runtime_error(
                            "Jump instruction has no operands. "
                            "Opcode: " + std::string(getOpCodeName(instr.opcode)) +
                            ", Instruction offset: " + std::to_string(i) +
                            ". This indicates malformed bytecode.");
                    }
                    break;

                case OpCode::SWITCH_STRING:
                {
                    if (instr.numOperands() < 2) {
                        throw std::runtime_error(
                            "SWITCH_STRING instruction has fewer than 2 operands. "
                            "Instruction offset: " + std::to_string(i) +
                            ". This indicates malformed bytecode.");
                    }
                    auto validateTarget = [&](uint64_t rawTarget) {
                        uint32_t target = static_cast<uint32_t>(rawTarget);
                        if (target >= instructions.size()) {
                            throw std::runtime_error(
                                "Invalid SWITCH_STRING jump target detected in updateAllJumpOffsets(). "
                                "Instruction offset: " + std::to_string(i) +
                                ", Jump target: " + std::to_string(target) +
                                ", Instruction count: " + std::to_string(instructions.size()) +
                                ". This indicates bytecode corruption during optimization.");
                        }
                    };
                    validateTarget(instr.inlineOperands[0]);
                    const size_t caseCount = static_cast<size_t>(instr.inlineOperands[1]);
                    for (size_t c = 0; c < caseCount; ++c) {
                        validateTarget(instr.operandAt(3 + c * 2));
                    }
                    break;
                }

                default:
                    break;
            }
        }

        invalidateFusionUnsafeTargets();
    }

    // Shifts the startOffset of every function/method/constructor that lives
    // AFTER `removalOffset` by `delta`. Does NOT update the instructionCount
    // of the function whose body the mutation happened inside — that's
    // shrinkContainingFunction's job (called from replaceInstructions /
    // removeInstructions before the underlying erase). Keep the two
    // responsibilities split so each function has one job.
    void BytecodeProgram::updateFunctionOffsets(size_t removalOffset, int delta) {
        functionRangesStale = true;
        for (auto& [name, metadata] : functions) {
            if (metadata.startOffset >= removalOffset) {
                int newOffset = static_cast<int>(metadata.startOffset) + delta;

                if (newOffset >= 0 && newOffset < static_cast<int>(instructions.size())) {
                    metadata.startOffset = static_cast<size_t>(newOffset);
                }
                else {
                    throw std::runtime_error(
                        "Function offset update error: Invalid offset for function '" + name + "'. "
                        "Old offset: " + std::to_string(metadata.startOffset) +
                        ", New offset: " + std::to_string(newOffset) +
                        ", Instruction count: " + std::to_string(instructions.size()) +
                        ". This indicates bytecode corruption during optimization.");
                }
            }
        }

        for (auto& classMeta : classes) {
            for (auto& method : classMeta.instanceMethods) {
                if (method.startOffset >= removalOffset) {
                    int newOffset = static_cast<int>(method.startOffset) + delta;
                    if (newOffset >= 0 && newOffset < static_cast<int>(instructions.size())) {
                        method.startOffset = static_cast<size_t>(newOffset);
                    }
                    else {
                        throw std::runtime_error(
                            "Method offset update error: Invalid offset for method '" +
                            classMeta.name + "::" + method.name + "'. "
                            "Old offset: " + std::to_string(method.startOffset) +
                            ", New offset: " + std::to_string(newOffset) +
                            ", Instruction count: " + std::to_string(instructions.size()));
                    }
                }
            }

            for (auto& method : classMeta.staticMethods) {
                if (method.startOffset >= removalOffset) {
                    int newOffset = static_cast<int>(method.startOffset) + delta;
                    if (newOffset >= 0 && newOffset < static_cast<int>(instructions.size())) {
                        method.startOffset = static_cast<size_t>(newOffset);
                    }
                    else {
                        throw std::runtime_error(
                            "Static method offset update error: Invalid offset for method '" +
                            classMeta.name + "::" + method.name + "'. "
                            "Old offset: " + std::to_string(method.startOffset) +
                            ", New offset: " + std::to_string(newOffset) +
                            ", Instruction count: " + std::to_string(instructions.size()));
                    }
                }
            }

            for (auto& ctor : classMeta.constructors) {
                if (ctor.startOffset >= removalOffset) {
                    int newOffset = static_cast<int>(ctor.startOffset) + delta;
                    if (newOffset >= 0 && newOffset < static_cast<int>(instructions.size())) {
                        ctor.startOffset = static_cast<size_t>(newOffset);
                    }
                    else {
                        throw std::runtime_error(
                            "Constructor offset update error: Invalid offset for constructor of class '" +
                            classMeta.name + "'. "
                            "Old offset: " + std::to_string(ctor.startOffset) +
                            ", New offset: " + std::to_string(newOffset) +
                            ", Instruction count: " + std::to_string(instructions.size()));
                    }
                }
            }
        }
    }

    void BytecodeProgram::updateExceptionTableOffsets(size_t removalOffset, int delta) {
        auto updateOffset = [removalOffset, delta, this](size_t& offset) {
            if (offset == SIZE_MAX) return;  // sentinel for absent handler
            if (offset >= removalOffset) {
                int newOffset = static_cast<int>(offset) + delta;
                if (newOffset >= 0 && newOffset < static_cast<int>(instructions.size())) {
                    offset = static_cast<size_t>(newOffset);
                }
                // Invalid offsets are tolerated here — they may resolve to a
                // valid target after a later optimization pass.
            }
        };

        for (auto& entry : globalExceptionTable.getEntriesMutable()) {
            updateOffset(entry.startIP);
            updateOffset(entry.endIP);
            updateOffset(entry.catchIP);
            updateOffset(entry.finallyIP);
        }

        for (auto& [name, metadata] : functions) {
            for (auto& entry : metadata.exceptionTable.getEntriesMutable()) {
                updateOffset(entry.startIP);
                updateOffset(entry.endIP);
                updateOffset(entry.catchIP);
                updateOffset(entry.finallyIP);
            }
        }
    }

    void BytecodeProgram::clearSourceLocations(size_t offset, size_t count) {
        const size_t end = std::min(offset + count, sourceLocations.size());
        for (size_t i = offset; i < end; ++i) {
            sourceLocations[i].reset();
        }
    }

    // Moves the location of every instruction at or after `afterOffset` by
    // `delta`. Where a moved location lands on one that stayed, the moved one
    // wins; a location that stayed and has nothing landing on it is kept.
    void BytecodeProgram::updateSourceLocationsAfterOffset(size_t afterOffset, int delta) {
        if (delta == 0 || afterOffset >= sourceLocations.size()) {
            return;
        }

        if (delta > 0) {
            sourceLocations.insert(sourceLocations.begin() + afterOffset, static_cast<size_t>(delta), std::nullopt);
            return;
        }

        const size_t gap = std::min(static_cast<size_t>(-delta), afterOffset);
        const size_t first = afterOffset - gap;
        // A slot of [first, afterOffset) that keeps its own location: nothing
        // lands on it. Park that location where the erase below will bring it
        // back. (The callers clear this range first, so this is a formality.)
        for (size_t slot = first; slot < afterOffset; ++slot) {
            const size_t source = slot + gap;
            const bool landing = source < sourceLocations.size() && sourceLocations[source].has_value();
            if (!landing && sourceLocations[slot].has_value()) {
                if (source >= sourceLocations.size()) {
                    sourceLocations.resize(source + 1);
                }
                sourceLocations[source] = std::move(sourceLocations[slot]);
            }
        }
        sourceLocations.erase(sourceLocations.begin() + first, sourceLocations.begin() + afterOffset);
    }
}
