#include "LambdaCaptures.hpp"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <vector>
#include "BytecodeProgram.hpp"
#include "OpCode.hpp"

namespace vm::bytecode
{
    namespace
    {
        using Instruction = BytecodeProgram::Instruction;

        struct Range
        {
            size_t start;
            size_t end;
        };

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

        Range bodyOf(const BytecodeProgram& program, const Instruction& lambda)
        {
            const auto name = static_cast<uint32_t>(lambda.operandAt(4));
            const auto* body = program.getFunction(program.getConstantPool().getString(name));
            const size_t start = lambda.operandAt(0);
            return {start, start + (body ? body->instructionCount : 0)};
        }

        // The functions, methods and lambdas that lie in [start, end).
        std::vector<Range> bodiesWithin(const BytecodeProgram& program, size_t start, size_t end)
        {
            std::vector<Range> bodies;
            for (const auto& [name, function] : program.getFunctions())
            {
                const Range body{function.startOffset, function.startOffset + function.instructionCount};
                const bool isAll = body.start == start && body.end == end;
                if (!function.isNative && !isAll && body.start >= start && body.end <= end) bodies.push_back(body);
            }
            std::ranges::sort(bodies, {}, &Range::start);
            return bodies;
        }

        // Calls visit(instruction, offset) for the code itself, without the bodies in it.
        void forOwnCode(const BytecodeProgram& program, const Range& code, const auto& visit)
        {
            const auto bodies = bodiesWithin(program, code.start, code.end);
            auto body = bodies.begin();
            for (size_t ip = code.start; ip < code.end; ++ip)
            {
                while (body != bodies.end() && body->end <= ip) ++body;
                if (body != bodies.end() && ip >= body->start) ip = body->end - 1;
                else visit(program.getInstruction(ip), ip);
            }
        }

        bool hasLambda(const BytecodeProgram& program, const Range& code)
        {
            for (size_t ip = code.start; ip < code.end; ++ip)
            {
                if (program.getInstruction(ip).opcode == OpCode::LAMBDA) return true;
            }
            return false;
        }

        bool jumpsBackTo(const Instruction& instr, size_t target)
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
                    return instr.inlineOperands[0] <= target;
                default:
                    return false;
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

        std::set<size_t> assignedSlots(const BytecodeProgram& program, const Range& code);

        // The variables of the function that creates the lambda which the lambda
        // assigns. In its own frame the captures come after the parameters.
        std::set<size_t> assignedCaptures(const BytecodeProgram& program, const Instruction& lambda)
        {
            const auto assigned = assignedSlots(program, bodyOf(program, lambda));
            std::set<size_t> slots;
            for (size_t i = 0; i < captureCount(lambda); ++i)
            {
                if (!isByValue(lambda, i) && assigned.contains(parameterCount(lambda) + i))
                    slots.insert(capturedSlot(lambda, i));
            }
            return slots;
        }

        // The slots of its frame that the code assigns, itself or through the
        // lambdas it creates.
        std::set<size_t> assignedSlots(const BytecodeProgram& program, const Range& code)
        {
            std::set<size_t> slots;
            forOwnCode(program, code, [&](const Instruction& instr, size_t)
            {
                if (const auto slot = assignedSlot(instr)) slots.insert(*slot);
                if (instr.opcode == OpCode::LAMBDA) slots.merge(assignedCaptures(program, instr));
            });
            return slots;
        }

        void addLambda(LambdaCaptures& captures, const BytecodeProgram& program, const Instruction& lambda)
        {
            captures.createsLambda = true;
            const Range body = bodyOf(program, lambda);
            if (body.end > body.start) captures.bodies.emplace(body.start, body.end);
            // A lambda without its body may do anything.
            captures.assignsVariable = captures.assignsVariable || body.end == body.start ||
                                       !assignedCaptures(program, lambda).empty();
            for (size_t i = 0; i < captureCount(lambda); ++i)
            {
                if (!isByValue(lambda, i)) captures.byReference.insert(capturedSlot(lambda, i));
            }
        }

        // The innermost function around `ip`, or the script.
        Range codeAround(const BytecodeProgram& program, size_t ip)
        {
            Range around{0, program.getInstructionCount()};
            for (const auto& [name, function] : program.getFunctions())
            {
                const Range body{function.startOffset, function.startOffset + function.instructionCount};
                if (function.isNative || ip < body.start || ip >= body.end) continue;
                if (body.end - body.start < around.end - around.start) around = body;
            }
            return around;
        }
    }

    bool LambdaCaptures::skipBody(size_t& ip) const
    {
        const auto body = bodies.find(ip);
        if (body == bodies.end()) return false;
        ip = body->second - 1;
        return true;
    }

    LambdaCaptures lambdaCapturesOf(const BytecodeProgram& program, size_t start, size_t end)
    {
        LambdaCaptures captures;
        const Range code{start, end};
        if (!hasLambda(program, code)) return captures;
        forOwnCode(program, code, [&](const Instruction& instr, size_t)
        {
            if (instr.opcode == OpCode::LAMBDA) addLambda(captures, program, instr);
        });
        return captures;
    }

    LambdaCaptures lambdaCapturesInLoop(const BytecodeProgram& program, size_t loopStart, size_t loopEnd)
    {
        LambdaCaptures captures;
        const Range code = codeAround(program, loopStart);
        if (!hasLambda(program, code)) return captures;

        std::map<size_t, const Instruction*> lambdas;
        size_t lastWayBack = loopEnd;  // the last jump to the loop from behind it
        forOwnCode(program, code, [&](const Instruction& instr, size_t ip)
        {
            if (instr.opcode == OpCode::LAMBDA) lambdas.emplace(ip, &instr);
            if (ip > lastWayBack && jumpsBackTo(instr, loopStart)) lastWayBack = ip;
        });
        for (const auto& [ip, lambda] : lambdas)
        {
            if (ip < lastWayBack) addLambda(captures, program, *lambda);
        }
        return captures;
    }
}
