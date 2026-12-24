#pragma once
#include <cstddef>
#include <cstdint>
#include "CompilerContext.hpp"
#include "../control/ExceptionContextManager.hpp"

namespace vm::compiler::visitors
{
    /**
     * Compiles the way out of a statement: a return, a break or a continue.
     * It closes the stack-object scopes it leaves. A finally block on the way
     * runs first, and so does the close() of an iterator that a return leaves
     * behind; when that ends, TryStatementHelper or IteratorClose compiles the
     * rest of the way out, from there.
     */
    class ExitCompiler
    {
    public:
        explicit ExitCompiler(CompilerContext& context);

        // RETURN takes its value from the top of the stack.
        void leave(control::TryExit exit, ast::ASTNode* node) const;

        // To the finally block of `context`, and on as `exit` says.
        void enterFinally(control::ExceptionContextManager::TryContext& context, control::TryExit exit,
                          ast::ASTNode* node) const;
        // null into a frame slot.
        void clear(size_t slot, ast::ASTNode* node) const;

        // MYT-382/MYT-384: a `break` at the current compile point binds to the
        // INNERMOST breakable construct. True when that is a loop, not a
        // switch. compileIf's guard narrowing asks it too, so that the two
        // can't drift.
        bool breakBindsToLoop() const;

    private:
        // What a jump goes to the end (or the next round) of.
        struct Target {
            size_t offset;
            uint32_t stackScopeDepth;
        };

        CompilerContext& ctx;

        Target targetOf(control::TryExit exit) const;
        // The value of a return, from the top of the stack.
        void keepResult(size_t slot, ast::ASTNode* node) const;
        void closeStackScopes(uint32_t targetDepth, ast::ASTNode* node) const;
        void finish(control::TryExit exit, ast::ASTNode* node) const;
    };
}
