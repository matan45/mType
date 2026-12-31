#include "BytecodeVerifier.hpp"
#include "BytecodeReader.hpp"
#include "../../constants/SecurityConstants.hpp"
#include <algorithm>

namespace vm::bytecode
{
    BytecodeVerifier::BytecodeVerifier(const BytecodeProgram& program)
        : program(program)
    {
    }

    void BytecodeVerifier::verify(const BytecodeProgram& program)
    {
        BytecodeVerifier verifier(program);
        verifier.verifyFunctions();
        verifier.collectFrames();
        verifier.assignFrames();
        verifier.verifyInstructions();
        verifier.verifyDeclarations();
    }

    void BytecodeVerifier::reject(size_t ip, const std::string& what) const
    {
        BytecodeReader::damaged("instruction " + std::to_string(ip) + " (" +
                                getOpCodeName(program.getInstruction(ip).opcode) + ") " + what);
    }

    void BytecodeVerifier::verifyFunctions() const
    {
        const size_t count = program.getInstructionCount();
        if (program.getEntryPoint() > count)
        {
            BytecodeReader::damaged("it starts after its last instruction");
        }
        if (program.getTopLevelLocalCount() > constants::security::MAX_LOCAL_STACK_PER_FRAME)
        {
            BytecodeReader::damaged("it has too many variables");
        }
        verifyExceptionTable(program.getGlobalExceptionTable(), 0, count);
        for (const auto& [name, function] : program.getFunctions())
        {
            verifyFunction(name, function);
        }
        for (const auto& name : program.getStaticInitializerFunctions())
        {
            if (!program.getFunction(name))
            {
                BytecodeReader::damaged("it has no function '" + name + "'");
            }
        }
    }

    void BytecodeVerifier::verifyFunction(const std::string& name,
                                          const BytecodeProgram::FunctionMetadata& function) const
    {
        namespace limits = constants::security;
        if (function.localCount > limits::MAX_LOCAL_STACK_PER_FRAME ||
            function.localVariableNames.size() > limits::MAX_LOCAL_STACK_PER_FRAME ||
            function.parameterCount > limits::MAX_PARAMETERS_PER_FUNCTION ||
            function.parameterNames.size() > limits::MAX_PARAMETERS_PER_FUNCTION ||
            function.parameterTypes.size() > limits::MAX_PARAMETERS_PER_FUNCTION)
        {
            BytecodeReader::damaged("function '" + name + "' has too many parameters or variables");
        }
        // A native function has no instructions.
        const size_t count = program.getInstructionCount();
        if (!function.isNative &&
            (function.startOffset > count || function.instructionCount > count - function.startOffset))
        {
            BytecodeReader::damaged("function '" + name + "' ends after the last instruction");
        }
        const size_t end = function.isNative ? 0 : function.startOffset + function.instructionCount;
        verifyExceptionTable(function.exceptionTable, function.startOffset, end);
    }

    void BytecodeVerifier::verifyExceptionTable(const ExceptionTable& table, size_t start, size_t end) const
    {
        for (const auto& entry : table.getEntries())
        {
            // An empty range, or one of another overload of the function (they
            // share the table), is for no instruction of this function.
            const bool applies = entry.startIP < entry.endIP && entry.startIP < end && entry.endIP > start;
            const size_t first = applies ? start : 0;
            const size_t last = applies ? end : program.getInstructionCount();
            const auto isHandler = [&](size_t ip) { return ip == SIZE_MAX || (ip >= first && ip < last); };
            if ((applies && (entry.startIP < start || entry.endIP > end)) ||
                !isHandler(entry.catchIP) || !isHandler(entry.finallyIP))
            {
                BytecodeReader::damaged("an exception handler is outside of its function");
            }
        }
    }

    void BytecodeVerifier::collectFrames()
    {
        frames.push_back({0, program.getInstructionCount(), program.getTopLevelLocalCount(), true});
        for (const auto& [name, function] : program.getFunctions())
        {
            if (!function.isNative && function.instructionCount > 0)
            {
                frames.push_back({function.startOffset, function.startOffset + function.instructionCount,
                                  function.localCount, function.isAsync});
            }
        }
        // An outer function before the ones in it. An overload is there under
        // two names; its two frames are the same.
        std::sort(frames.begin() + 1, frames.end(), [](const Frame& a, const Frame& b) {
            return a.start != b.start ? a.start < b.start : a.end > b.end;
        });
    }

    void BytecodeVerifier::assignFrames()
    {
        frameOf.resize(program.getInstructionCount());
        std::vector<uint32_t> open{0};
        uint32_t next = 1;
        for (size_t ip = 0; ip < frameOf.size(); ++ip)
        {
            while (frames[open.back()].end <= ip)
            {
                open.pop_back();
            }
            for (; next < frames.size() && frames[next].start == ip; ++next)
            {
                if (frames[next].end > frames[open.back()].end)
                {
                    BytecodeReader::damaged("two of its functions overlap");
                }
                open.push_back(next);
            }
            frameOf[ip] = open.back();
        }
    }

    void BytecodeVerifier::verifyInstructions() const
    {
        const auto& instructions = program.getInstructions();
        for (size_t ip = 0; ip < instructions.size(); ++ip)
        {
            const Instruction& instruction = instructions[ip];
            const OpCodeOperands operands = operandsOf(instruction.opcode);
            const size_t count = instruction.numOperands();
            if (count < operands.least || count > operands.most)
            {
                reject(ip, "has " + std::to_string(count) + " operands");
            }
            for (size_t i = 0; i < std::min(count, operands.kinds.size()); ++i)
            {
                verifyOperand(ip, operands.kinds[i], instruction.inlineOperands[i]);
            }
            verifyOperandList(ip);
            if (instruction.opcode == OpCode::AWAIT && !frames[frameOf[ip]].mayAwait)
            {
                // MYT-699: an older compiler let any method await.
                reject(ip, "is in a function that is not async");
            }
        }
    }

    void BytecodeVerifier::verifyOperand(size_t ip, OperandKind kind, uint64_t operand) const
    {
        const auto& constants = program.getConstantPool();
        switch (kind)
        {
        case OperandKind::NUMBER:
            break;
        case OperandKind::INT_CONSTANT:
            verifyConstant(ip, operand, constants.integers.size());
            break;
        case OperandKind::FLOAT_CONSTANT:
            verifyConstant(ip, operand, constants.floats.size());
            break;
        case OperandKind::STRING_CONSTANT:
            verifyString(ip, operand);
            break;
        case OperandKind::LOCAL:
            verifyLocal(ip, operand);
            break;
        case OperandKind::TARGET:
            verifyTarget(ip, operand);
            break;
        case OperandKind::FUNCTION:
            if (operand >= program.getFunctionCount())
            {
                reject(ip, "calls a function that is not there");
            }
            break;
        case OperandKind::STACK_VALUES:
            // Each of them was put there by an instruction before this one.
            if (operand > ip)
            {
                reject(ip, "takes " + std::to_string(operand) + " values");
            }
            break;
        }
    }

    void BytecodeVerifier::verifyTarget(size_t ip, uint64_t target) const
    {
        // To the end of its function: a jump behind a `return`, which nothing
        // reaches, or script code after the last instruction.
        const uint32_t frame = frameOf[ip];
        const bool inside = target < frameOf.size() && frameOf[target] == frame;
        if (!inside && target != frames[frame].end)
        {
            reject(ip, "goes to " + std::to_string(target) + ", outside of its function");
        }
    }

    void BytecodeVerifier::verifyLocal(size_t ip, uint64_t slot) const
    {
        if (slot >= frames[frameOf[ip]].locals)
        {
            reject(ip, "uses the variable " + std::to_string(slot) + " of " +
                           std::to_string(frames[frameOf[ip]].locals));
        }
    }

    void BytecodeVerifier::verifyConstant(size_t ip, uint64_t index, size_t poolSize) const
    {
        if (index >= poolSize)
        {
            reject(ip, "uses the constant " + std::to_string(index) + " of " + std::to_string(poolSize));
        }
    }

    void BytecodeVerifier::verifyString(size_t ip, uint64_t index) const
    {
        verifyConstant(ip, index, program.getConstantPool().strings.size());
    }
}
