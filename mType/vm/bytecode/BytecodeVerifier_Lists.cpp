#include "BytecodeVerifier.hpp"
#include "../../constants/SecurityConstants.hpp"

namespace vm::bytecode
{
    void BytecodeVerifier::verifyOperandList(size_t ip) const
    {
        const Instruction& instruction = program.getInstruction(ip);
        switch (instruction.opcode)
        {
        case OpCode::LAMBDA:
            verifyLambda(ip);
            break;
        case OpCode::SWITCH_STRING:
            verifySwitch(ip);
            break;
        case OpCode::BIND_TYPE_ARGS:
            verifyTypeArguments(ip);
            break;
        // [fields, a slot of each]
        case OpCode::STRUCT_HASH_INT:
            verifyOperandCount(ip, 1 + static_cast<size_t>(instruction.inlineOperands[0]));
            break;
        // [class, fields, a slot of each]
        case OpCode::STRUCT_EQ_INT:
            verifyOperandCount(ip, 2 + static_cast<size_t>(instruction.inlineOperands[1]));
            break;
        // [element type, dimensions, how many of them have a size]
        case OpCode::NEW_ARRAY_MULTI:
            if (instruction.inlineOperands[1] > constants::security::MAX_TYPE_NESTING ||
                instruction.inlineOperands[2] > instruction.inlineOperands[1])
            {
                reject(ip, "has no such dimensions");
            }
            break;
        default:
            break;
        }
    }

    void BytecodeVerifier::verifyOperandCount(size_t ip, size_t expected) const
    {
        const size_t count = program.getInstruction(ip).numOperands();
        if (count != expected)
        {
            reject(ip, "has " + std::to_string(count) + " operands instead of " + std::to_string(expected));
        }
    }

    // [start, parameters, captures, interface, function name, a slot per capture, a name
    // per parameter, a name per capture, a bit per capture] (emitLambdaInstruction)
    void BytecodeVerifier::verifyLambda(size_t ip) const
    {
        constexpr size_t FIXED = 5;
        constexpr size_t BITS = 64;
        const Instruction& lambda = program.getInstruction(ip);
        const uint64_t parameters = lambda.inlineOperands[1];
        const uint64_t captures = lambda.inlineOperands[2];
        const size_t count = lambda.numOperands();
        if (parameters > count || captures > count)
        {
            reject(ip, "has " + std::to_string(count) + " operands");
        }
        const size_t names = FIXED + captures;
        const size_t modes = names + parameters + captures;
        verifyOperandCount(ip, modes + (captures + BITS - 1) / BITS);

        if (!program.lambdaInterfaces().contains(lambda.operandAt(3)))
        {
            reject(ip, "is for an interface that is not listed");
        }
        verifyString(ip, lambda.operandAt(4));
        const auto* function = program.getFunction(program.getConstantPool().getString(lambda.operandAt(4)));
        if (!function || function->isNative || function->startOffset != lambda.inlineOperands[0] ||
            function->parameterCount != parameters)
        {
            reject(ip, "has no function");
        }
        for (size_t i = FIXED; i < names; ++i)
        {
            verifyLocal(ip, lambda.operandAt(i));
        }
        for (size_t i = names; i < modes; ++i)
        {
            verifyString(ip, lambda.operandAt(i));
        }
    }

    // [default target, cases, (text, target) of each]
    void BytecodeVerifier::verifySwitch(size_t ip) const
    {
        const Instruction& instruction = program.getInstruction(ip);
        const uint64_t cases = instruction.inlineOperands[1];
        if (cases > instruction.numOperands())
        {
            reject(ip, "has " + std::to_string(cases) + " cases");
        }
        verifyOperandCount(ip, 2 + 2 * static_cast<size_t>(cases));
        for (size_t i = 2; i < instruction.numOperands(); i += 2)
        {
            verifyString(ip, instruction.operandAt(i));
            verifyTarget(ip, instruction.operandAt(i + 1));
        }
    }

    // [bindings, (parameter name, TypeArgValueKind, type name) of each]
    void BytecodeVerifier::verifyTypeArguments(size_t ip) const
    {
        const Instruction& instruction = program.getInstruction(ip);
        const uint64_t bindings = instruction.inlineOperands[0];
        if (bindings > instruction.numOperands())
        {
            reject(ip, "has " + std::to_string(bindings) + " type arguments");
        }
        verifyOperandCount(ip, 1 + 3 * static_cast<size_t>(bindings));
        for (size_t i = 1; i < instruction.numOperands(); i += 3)
        {
            verifyString(ip, instruction.operandAt(i));
            verifyString(ip, instruction.operandAt(i + 2));
            if (instruction.operandAt(i + 1) > static_cast<uint64_t>(TypeArgValueKind::ForwardFromCaller))
            {
                reject(ip, "has a type argument of no kind");
            }
        }
    }
}
