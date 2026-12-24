#pragma once
#include <cstddef>
#include <string>
#include "CompilerContext.hpp"
#include "../../bytecode/OpCode.hpp"

namespace vm::compiler::visitors
{
    /**
     * A local slot of the current frame that no source name reaches, for a
     * value that is evaluated once and needed again. The slot is given back
     * when the object goes out of scope: the last temporary goes first, as C++
     * destroys them.
     */
    class TemporaryLocal
    {
    public:
        // `name` starts with `$`, so that no variable of the program has it.
        TemporaryLocal(CompilerContext& context, std::string name, ast::ASTNode* site);
        ~TemporaryLocal();
        TemporaryLocal(const TemporaryLocal&) = delete;
        TemporaryLocal& operator=(const TemporaryLocal&) = delete;

        // Keeps the value on top of the stack, which stays there.
        void store() const;
        // Takes the value on top of the stack.
        void keep() const;
        void load() const;
        // Same, with the source location of `node`.
        void loadAt(ast::ASTNode* node) const;
        // Relative to the frame.
        size_t getSlot() const { return slot; }

    private:
        CompilerContext& ctx;
        std::string name;
        ast::ASTNode* site;
        size_t slot;  // frame-relative

        void emit(bytecode::OpCode opcode, ast::ASTNode* node) const;
    };
}
