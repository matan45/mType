#include "BytecodeProgram.hpp"
#include "OpCodeOperands.hpp"
#include "../../value/StringValue.hpp"
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace vm::bytecode
{
    // === Instruction ===

    BytecodeProgram::Instruction::Instruction() : opcode(OpCode::NOP) {}

    BytecodeProgram::Instruction::Instruction(OpCode op) : opcode(op) {}

    BytecodeProgram::Instruction::Instruction(OpCode op, uint64_t operand1)
        : opcode(op), operandCount(1)
    {
        inlineOperands[0] = operand1;
    }

    BytecodeProgram::Instruction::Instruction(OpCode op, uint64_t operand1, uint64_t operand2)
        : opcode(op), operandCount(2)
    {
        inlineOperands[0] = operand1;
        inlineOperands[1] = operand2;
    }

    BytecodeProgram::Instruction::Instruction(OpCode op, std::vector<uint64_t> ops)
        : opcode(op)
    {
        loadOperands(ops.data(), ops.size());
    }

    BytecodeProgram::Instruction::Instruction(const Instruction& other)
        : opcode(other.opcode), flags(other.flags), operandCount(other.operandCount)
    {
        inlineOperands[0] = other.inlineOperands[0];
        inlineOperands[1] = other.inlineOperands[1];
        inlineOperands[2] = other.inlineOperands[2];
        if (other.operandCount > 3) {
            size_t n = static_cast<size_t>(other.operandCount) - 3;
            overflow = std::make_unique<uint64_t[]>(n);
            for (size_t i = 0; i < n; ++i) overflow[i] = other.overflow[i];
        }
    }

    BytecodeProgram::Instruction& BytecodeProgram::Instruction::operator=(const Instruction& other)
    {
        if (this == &other) return *this;
        opcode = other.opcode;
        flags = other.flags;
        operandCount = other.operandCount;
        inlineOperands[0] = other.inlineOperands[0];
        inlineOperands[1] = other.inlineOperands[1];
        inlineOperands[2] = other.inlineOperands[2];
        if (other.operandCount > 3) {
            size_t n = static_cast<size_t>(other.operandCount) - 3;
            overflow = std::make_unique<uint64_t[]>(n);
            for (size_t i = 0; i < n; ++i) overflow[i] = other.overflow[i];
        } else {
            overflow.reset();
        }
        return *this;
    }

    void BytecodeProgram::Instruction::loadOperands(const uint64_t* src, size_t count)
    {
        // MYT-612: the count is a uint8_t; a larger one was truncated, which
        // left operandAt() reading past the operands it reported.
        if (count > 255)
        {
            throw std::length_error("instruction has " + std::to_string(count) +
                                    " operands; at most 255 are supported");
        }
        operandCount = static_cast<uint8_t>(count);
        size_t inline_n = count < 3 ? count : 3;
        for (size_t i = 0; i < inline_n; ++i) inlineOperands[i] = src[i];
        // Zero unused inline slots so disassembly / debug dumps don't show stale data.
        for (size_t i = inline_n; i < 3; ++i) inlineOperands[i] = 0;
        if (count > 3) {
            size_t overflow_n = count - 3;
            overflow = std::make_unique<uint64_t[]>(overflow_n);
            for (size_t i = 0; i < overflow_n; ++i) overflow[i] = src[i + 3];
        } else {
            overflow.reset();
        }
    }

    // === ConstantPool ===

    size_t BytecodeProgram::ConstantPool::addInteger(int64_t value) {
        integers.push_back(value);
        return integers.size() - 1;
    }

    size_t BytecodeProgram::ConstantPool::addFloat(double value) {
        floats.push_back(value);
        return floats.size() - 1;
    }

    size_t BytecodeProgram::ConstantPool::addString(const std::string& value) {
        auto it = stringIndexMap.find(value);
        if (it != stringIndexMap.end()) {
            return it->second;
        }
        size_t index = strings.size();
        strings.push_back(value);
        stringIndexMap[value] = index;
        return index;
    }

    int64_t BytecodeProgram::ConstantPool::getInteger(size_t index) const {
        return integers.at(index);
    }

    double BytecodeProgram::ConstantPool::getFloat(size_t index) const {
        return floats.at(index);
    }

    const std::string& BytecodeProgram::ConstantPool::getString(size_t index) const {
        return strings.at(index);
    }

    const value::Value& BytecodeProgram::ConstantPool::makeLiteral(size_t index) const {
        value::Value literal = value::stringValue(strings.at(index));
        if (literals.size() < strings.size()) {
            literals.resize(strings.size());
        }
        return literals[index] = std::move(literal);
    }

    void BytecodeProgram::ConstantPool::shrinkStrings(size_t count) {
        for (size_t i = count; i < strings.size(); ++i) {
            stringIndexMap.erase(strings[i]);
        }
        strings.resize(count);
        literals.resize(std::min(literals.size(), count));
    }

    // === BytecodeProgram ===

    BytecodeProgram::BytecodeProgram() : entryPoint(0) {}

    uint32_t BytecodeProgram::Identity::next() noexcept
    {
        static std::atomic<uint32_t> last{0};
        return ++last;
    }

    BytecodeProgram BytecodeProgram::clone() const
    {
        if (vmClaim.taken)
        {
            // MYT-645: its instructions may be rewritten to forms that need
            // the VM's inline-cache state, which points at that VM's classes.
            throw std::logic_error(
                "BytecodeProgram::clone: a program a VM has taken cannot be cloned "
                "(its instructions and inline caches belong to that VM); compile the source again");
        }
        BytecodeProgram copy(*this);
        // Filled only while a VM runs the program: empty here, cleared in case.
        copy.cachedStates.clear();
        copy.primitiveWrapperCache.clear();
        copy.staticFieldBindings.reset();
        copy.objectConstructionCache.clear();
        copy.jitStableSlotPool.clear();
        return copy;
    }

    void BytecodeProgram::validateInstructionOperands() const
    {
        for (size_t ip = 0; ip < instructions.size(); ++ip)
        {
            const auto& instr = instructions[ip];
            const uint8_t required = operandsOf(instr.opcode).least;
            if (instr.numOperands() < required)
            {
                throw std::runtime_error(
                    std::string("Bytecode validation: opcode ") +
                    getOpCodeName(instr.opcode) +
                    " at instruction " + std::to_string(ip) +
                    " requires at least " + std::to_string(static_cast<int>(required)) +
                    " operand(s) but has " + std::to_string(instr.numOperands()));
            }

            if (instr.opcode == OpCode::SWITCH_STRING)
            {
                const size_t caseCount = static_cast<size_t>(instr.inlineOperands[1]);
                const size_t expected = 2 + caseCount * 2;
                if (instr.numOperands() != expected)
                {
                    throw std::runtime_error(
                        "Bytecode validation: SWITCH_STRING at instruction " +
                        std::to_string(ip) + " expects " + std::to_string(expected) +
                        " operand(s) from caseCount but has " +
                        std::to_string(instr.numOperands()));
                }
            }
        }
    }

    const uint64_t* BytecodeProgram::materializeStableOperandSlice(
        const Instruction& instr, size_t start, size_t count) const
    {
        // Operands are split inline/overflow at index 3, so a slice may straddle
        // the boundary. Always copy into a stable heap-owned buffer for the JIT
        // immediate. std::list node addresses (and the inner vector's data()
        // pointer, since we don't grow the vector after emplace_back) remain
        // stable across subsequent slice materializations.
        auto& buf = jitStableSlotPool.emplace_back(count);
        for (size_t i = 0; i < count; ++i) {
            buf[i] = instr.operandAt(start + i);
        }
        return buf.data();
    }

    void BytecodeProgram::emit(OpCode opcode) {
        instructions.emplace_back(opcode);
        invalidateFusionUnsafeTargets();
    }

    void BytecodeProgram::emit(OpCode opcode, uint64_t operand) {
        instructions.emplace_back(opcode, operand);
        invalidateFusionUnsafeTargets();
    }

    void BytecodeProgram::emit(OpCode opcode, uint64_t operand1, uint64_t operand2) {
        instructions.emplace_back(opcode, operand1, operand2);
        invalidateFusionUnsafeTargets();
    }

    void BytecodeProgram::emit(OpCode opcode, const std::vector<uint64_t>& operands) {
        instructions.emplace_back(opcode, operands);
        invalidateFusionUnsafeTargets();
    }

    size_t BytecodeProgram::getCurrentOffset() const {
        return instructions.size();
    }

    void BytecodeProgram::patchJump(size_t instructionIndex, uint64_t targetOffset) {
        if (instructionIndex < instructions.size() && instructions[instructionIndex].hasOperands()) {
            instructions[instructionIndex].setOperand0(targetOffset);
        }
    }

    void BytecodeProgram::setLastInstructionFlags(uint8_t flags) {
        if (!instructions.empty()) {
            instructions.back().flags = flags;
        }
    }

    const BytecodeProgram::Instruction& BytecodeProgram::getInstruction(size_t offset) const {
        return instructions.at(offset);
    }

    BytecodeProgram::Instruction& BytecodeProgram::getMutableInstruction(size_t offset) {
        return instructions.at(offset);
    }

    const std::vector<BytecodeProgram::Instruction>& BytecodeProgram::getInstructions() const {
        return instructions;
    }

    size_t BytecodeProgram::getInstructionCount() const {
        return instructions.size();
    }
}
