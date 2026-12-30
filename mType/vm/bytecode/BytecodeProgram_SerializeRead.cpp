#include "BytecodeProgram.hpp"
#include "BytecodeFormatVersion.hpp"
#include "BytecodeReader.hpp"
#include "BytecodeVerifier.hpp"
#include "OpCodeOperands.hpp"
#include "SealedBlock.hpp"
#include "../../constants/SecurityConstants.hpp"
#include <cstdint>
#include <istream>
#include <stdexcept>

namespace vm::bytecode
{
    namespace
    {
        namespace limits = constants::security;

        // Reads what stands before the program: which file this is, and of
        // which format version.
        void requireReadableFormat(std::istream& in)
        {
            uint32_t magic = 0;
            in.read(reinterpret_cast<char*>(&magic), sizeof(magic));
            if (!in || magic != BYTECODE_MAGIC) {
                throw std::runtime_error("Invalid bytecode file: bad magic number");
            }

            uint32_t version = 0;
            in.read(reinterpret_cast<char*>(&version), sizeof(version));
            if (!in) {
                BytecodeReader::damaged("it ends too early");
            }
            if (version != BYTECODE_FORMAT_VERSION) {
                throw std::runtime_error(
                    "Bytecode file format version " + std::to_string(version) +
                    " does not match the interpreter (expected " +
                    std::to_string(BYTECODE_FORMAT_VERSION) + "). " +
                    (version < BYTECODE_FORMAT_VERSION
                        ? "The .mtc was produced by an older compiler — recompile from source."
                        : "The .mtc was produced by a newer compiler — upgrade the interpreter."));
            }
        }

        // Runtime-only opcodes are the product of the interpreter rewriting
        // its instructions; what they need besides their operands is in no
        // file (MYT-173, MYT-194).
        OpCode readOpCode(BytecodeReader& in, size_t at)
        {
            const auto opcode = static_cast<OpCode>(in.primitive<uint8_t>());
            if (!isValidOpCode(opcode)) {
                BytecodeReader::damaged("instruction " + std::to_string(at) + " is none");
            }
            if (isRuntimeOnly(opcode)) {
                BytecodeReader::damaged("instruction " + std::to_string(at) + " is " + getOpCodeName(opcode) +
                                        ", which no compiler writes");
            }
            return opcode;
        }
    }

    BytecodeProgram BytecodeProgram::deserialize(std::istream& in) {
        requireReadableFormat(in);
        const std::string body = SealedBlock::read(in);
        BytecodeReader reader(body);

        BytecodeProgram program;
        program.readBody(reader);
        if (!reader.atEnd()) {
            BytecodeReader::damaged("it goes on after its end");
        }
        // The executors and the JIT use the indices in the program as they are.
        BytecodeVerifier::verify(program);
        return program;
    }

    // In the order of BytecodeProgram::writeBody.
    void BytecodeProgram::readBody(BytecodeReader& in) {
        entryPoint = in.primitive<size_t>();
        readConstantPool(in);
        readInstructions(in);
        readFunctions(in);
        readSourceLocations(in);
        readClasses(in);
        readInterfaces(in);
        readExceptionTable(in, globalExceptionTable);
        // MYT-108: annotation declarations (.mtc v5+).
        readAnnotationDeclarations(in);
        // MYT-290: static-initializer function names.
        staticInitializerFunctions = in.stringVector();
        lambdaInterfaceTable.read(in);
        // Top-level local names enable debugger variable inspection.
        topLevelLocalNames = in.stringVector();
        topLevelLocalCount = topLevelLocalNames.size();
        sourceFilePath = in.string();
        // MYT-757 (v23): each has the lengths of two strings and the hash.
        libraries.resize(in.count(limits::MAX_MTCLIB_DEPENDENCIES, "libraries", 2 * sizeof(size_t) + sizeof(uint64_t)));
        for (auto& library : libraries) {
            library.name = in.string();
            library.version = in.string();
            library.sourceHash = in.primitive<uint64_t>();
        }
    }

    void BytecodeProgram::readConstantPool(BytecodeReader& in) {
        constantPool.integers.resize(in.count(limits::MAX_CONSTANT_POOL_ENTRIES, "int constants", sizeof(int64_t)));
        in.raw(constantPool.integers.data(), constantPool.integers.size() * sizeof(int64_t));

        constantPool.floats.resize(in.count(limits::MAX_CONSTANT_POOL_ENTRIES, "float constants", sizeof(double)));
        in.raw(constantPool.floats.data(), constantPool.floats.size() * sizeof(double));

        constantPool.strings.resize(in.count(limits::MAX_CONSTANT_POOL_ENTRIES, "string constants", sizeof(size_t)));
        constantPool.stringIndexMap.reserve(constantPool.strings.size());
        for (size_t i = 0; i < constantPool.strings.size(); ++i) {
            constantPool.strings[i] = in.string();
            constantPool.stringIndexMap[constantPool.strings[i]] = i;
        }
    }

    void BytecodeProgram::readInstructions(BytecodeReader& in) {
        // Each has its opcode, its flags and its operand count.
        constexpr size_t LEAST_BYTES = 2 * sizeof(uint8_t) + sizeof(size_t);
        instructions.resize(in.count(limits::MAX_INSTRUCTION_COUNT, "instructions", LEAST_BYTES));
        uint64_t operands[limits::MAX_OPERANDS_PER_INSTR];
        for (size_t i = 0; i < instructions.size(); ++i) {
            Instruction& instruction = instructions[i];
            instruction.opcode = readOpCode(in, i);
            instruction.flags = in.primitive<uint8_t>();
            const size_t count = in.count(limits::MAX_OPERANDS_PER_INSTR, "operands", sizeof(uint64_t));
            in.raw(operands, count * sizeof(uint64_t));
            instruction.loadOperands(operands, count);
        }
    }

    void BytecodeProgram::readSourceLocations(BytecodeReader& in) {
        const std::vector<std::string> files = in.stringVector();
        // Each has its instruction, line, column and file.
        const size_t count = in.count(instructions.size() + 1, "source locations",
                                      sizeof(size_t) + 3 * sizeof(uint32_t));
        for (size_t i = 0; i < count; ++i) {
            const size_t offset = in.primitive<size_t>();
            const uint32_t line = in.primitive<uint32_t>();
            const uint32_t column = in.primitive<uint32_t>();
            const uint32_t file = in.primitive<uint32_t>();
            if (offset > instructions.size() || file >= files.size()) {
                BytecodeReader::damaged("a source location belongs to no instruction or file");
            }
            addSourceLocation(offset, line, column, files[file]);
        }
    }
}
