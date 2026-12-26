#include "LambdaSites.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include "BytecodeProgram.hpp"
#include "OpCode.hpp"

namespace vm::bytecode
{
    namespace
    {
        using Instruction = BytecodeProgram::Instruction;

        // The operands of LAMBDA (see LambdaExecutor).
        size_t parameterCount(const Instruction& lambda) { return lambda.operandAt(1); }
        size_t captureCount(const Instruction& lambda) { return lambda.operandAt(2); }
        size_t capturedSlot(const Instruction& lambda, size_t capture) { return lambda.operandAt(5 + capture); }

        bool isByValue(const Instruction& lambda, size_t capture)
        {
            const size_t modes = 5 + 2 * captureCount(lambda) + parameterCount(lambda);
            const size_t word = modes + capture / 64;
            return word < lambda.numOperands() && ((lambda.operandAt(word) >> (capture % 64)) & 1u) != 0;
        }

        std::optional<size_t> jumpTarget(const Instruction& instr)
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
                    return static_cast<size_t>(instr.inlineOperands[0]);
                default:
                    return std::nullopt;
            }
        }

        std::optional<size_t> assignedSlot(const Instruction& instr)
        {
            switch (instr.opcode)
            {
                case OpCode::STORE_LOCAL:
                case OpCode::STORE_LOCAL_INT:
                case OpCode::STORE_LOCAL_FLOAT:
                case OpCode::STORE_LOCAL_BOOL:
                case OpCode::STORE_LOCAL_BOXED_INST:
                case OpCode::ADD_INT_STORE_LOCAL:
                    return static_cast<size_t>(instr.inlineOperands[0]);
                case OpCode::LOAD_STORE_LOCAL:
                    return static_cast<size_t>(instr.inlineOperands[1]);
                default:
                    return std::nullopt;
            }
        }

        LambdaSite siteOf(const BytecodeProgram& program, const Instruction& lambda, size_t offset)
        {
            LambdaSite site;
            site.offset = offset;
            site.bodyStart = lambda.operandAt(0);
            const auto name = static_cast<uint32_t>(lambda.operandAt(4));
            const auto* body = program.getFunction(program.getConstantPool().getString(name));
            site.bodyEnd = site.bodyStart + (body ? body->instructionCount : 0);

            static const std::vector<size_t> kNone;
            const auto& assignedInBody =
                site.hasBody() ? program.lambdasOf(site.bodyStart, site.bodyEnd).assignedSlots : kNone;
            for (size_t i = 0; i < captureCount(lambda); ++i)
            {
                if (isByValue(lambda, i)) continue;
                const size_t slot = capturedSlot(lambda, i);
                site.byReference.push_back(slot);
                // In the frame of the lambda the captures come after the parameters.
                if (std::ranges::binary_search(assignedInBody, parameterCount(lambda) + i))
                    site.assigned.push_back(slot);
            }
            return site;
        }

        void addInstruction(CodeLambdas& lambdas, const BytecodeProgram& program, size_t offset)
        {
            const auto& instr = program.getInstruction(offset);
            if (const auto slot = assignedSlot(instr)) lambdas.assignedSlots.push_back(*slot);
            if (const auto target = jumpTarget(instr); target && *target <= offset)
                lambdas.jumpsBack.emplace_back(offset, *target);
            if (instr.opcode != OpCode::LAMBDA) return;
            lambdas.sites.push_back(siteOf(program, instr, offset));
            const auto& assigned = lambdas.sites.back().assigned;
            lambdas.assignedSlots.insert(lambdas.assignedSlots.end(), assigned.begin(), assigned.end());
        }
    }

    CodeLambdas findLambdas(const BytecodeProgram& program, size_t start, size_t end)
    {
        CodeLambdas lambdas;
        const auto bodies = program.functionsWithin(start, end);
        auto body = bodies.begin();
        for (size_t offset = start; offset < end; ++offset)
        {
            while (body != bodies.end() && body->second <= offset) ++body;
            if (body != bodies.end() && offset >= body->first) offset = body->second - 1;
            else addInstruction(lambdas, program, offset);
        }
        if (lambdas.sites.empty()) lambdas.jumpsBack.clear();
        std::ranges::sort(lambdas.assignedSlots);
        const auto repeated = std::ranges::unique(lambdas.assignedSlots);
        lambdas.assignedSlots.erase(repeated.begin(), repeated.end());
        return lambdas;
    }
}
