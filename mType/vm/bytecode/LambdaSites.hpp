#pragma once
#include <cstddef>
#include <utility>
#include <vector>

namespace vm::bytecode
{
    class BytecodeProgram;

    // A LAMBDA instruction, and what its lambda does with the variables of the
    // code that creates it.
    struct LambdaSite
    {
        size_t offset = 0;
        // The body, [start, end); empty when the program has no function of
        // that name.
        size_t bodyStart = 0;
        size_t bodyEnd = 0;
        std::vector<size_t> byReference;  // frame slots it reads where they are
        std::vector<size_t> assigned;     // those of them that it assigns

        bool hasBody() const { return bodyEnd > bodyStart; }
    };

    // The lambdas that a function, or the script, creates in its own code.
    struct CodeLambdas
    {
        std::vector<LambdaSite> sites;  // by offset
        // Its jumps back, from and to. Only when it creates lambdas.
        std::vector<std::pair<size_t, size_t>> jumpsBack;
        // The slots of its frame that it assigns, itself or through a lambda.
        std::vector<size_t> assignedSlots;
    };

    // Of the code in [start, end), which is a function or the script. The
    // program keeps the answer: BytecodeProgram::lambdasOf.
    CodeLambdas findLambdas(const BytecodeProgram& program, size_t start, size_t end);
}
