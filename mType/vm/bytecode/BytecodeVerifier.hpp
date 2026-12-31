#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "BytecodeProgram.hpp"
#include "OpCodeOperands.hpp"

namespace vm::bytecode
{
    // Checks a program read from a file, once, when it is loaded: the VM and
    // the JIT use its indices, jump targets, slots and tables as they are.
    // SealedBlock finds a file that was changed after it was written; this
    // finds one that was written wrong.
    class BytecodeVerifier
    {
    public:
        // Throws the error of BytecodeReader::damaged.
        static void verify(const BytecodeProgram& program);

    private:
        using Instruction = BytecodeProgram::Instruction;

        // The instructions [start, end) of a function, or the whole program for
        // the code outside of all functions, and how many slots they can use.
        struct Frame
        {
            size_t start;
            size_t end;
            size_t locals;
            bool mayAwait;  // async, or the code outside of all functions
        };

        const BytecodeProgram& program;
        std::vector<Frame> frames;       // the first is the whole program
        std::vector<uint32_t> frameOf;   // of each instruction, the innermost

        explicit BytecodeVerifier(const BytecodeProgram& program);

        // Functions lie next to or within each other.
        void collectFrames();
        void assignFrames();

        void verifyFunctions() const;
        void verifyFunction(const std::string& name, const BytecodeProgram::FunctionMetadata& function) const;
        void verifyExceptionTable(const ExceptionTable& table, size_t start, size_t end) const;
        void verifyInstructions() const;
        void verifyOperand(size_t ip, OperandKind kind, uint64_t operand) const;
        void verifyTarget(size_t ip, uint64_t target) const;
        void verifyLocal(size_t ip, uint64_t slot) const;
        void verifyConstant(size_t ip, uint64_t index, size_t poolSize) const;
        void verifyString(size_t ip, uint64_t index) const;

        // BytecodeVerifier_Lists.cpp: the operands after the third.
        void verifyOperandList(size_t ip) const;
        void verifyOperandCount(size_t ip, size_t expected) const;
        void verifyLambda(size_t ip) const;
        void verifySwitch(size_t ip) const;
        void verifyTypeArguments(size_t ip) const;

        // BytecodeVerifier_Declarations.cpp: the tables of classes and interfaces.
        void verifyDeclarations() const;
        void verifyClass(const BytecodeProgram::ClassMetadata& classMeta) const;
        void verifyMethod(const std::string& className, const BytecodeProgram::MethodMetadata& method) const;
        void verifyConstructor(const std::string& className, const BytecodeProgram::ConstructorMetadata& ctor) const;
        void verifyInterface(const BytecodeProgram::InterfaceMetadata& meta) const;

        [[noreturn]] void reject(size_t ip, const std::string& what) const;
    };
}
