#pragma once
#include "CompilerContext.hpp"
#include "ExitCompiler.hpp"
#include "TemporaryLocal.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>
#include "../../bytecode/ExceptionTable.hpp"
#include "../../../ast/nodes/statements/TryNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::visitors
{
    /**
     * Compiles try-catch-finally statements.
     *
     * The code of a finally block exists once. Every way into it (the end of
     * the try block, a return, a break, an exception) first notes in a local
     * what follows the block; the code after the block does that.
     */
    class TryStatementHelper
    {
    public:
        explicit TryStatementHelper(CompilerContext& context);
        ~TryStatementHelper() = default;

        value::Value compileTry(ast::TryNode* node);

    private:
        // Bytecode offsets [start, end).
        struct Region {
            size_t start;
            size_t end;
        };

        // The locals a finally block needs at its end. They belong to the
        // frame, so what the block calls or awaits does not change them.
        struct FinallyLocals {
            FinallyLocals(CompilerContext& ctx, ast::ASTNode* site);
            TemporaryLocal exit;    // a TryExit
            TemporaryLocal result;  // of a return
            TemporaryLocal thrown;  // the exception to throw again
        };

        CompilerContext& ctx;
        ExitCompiler exits;

        Region compileInScope(ast::ASTNode* block);
        // A try or catch block ends: on to the finally block, or past the
        // statement (with a jump that is added to `endJumps`).
        void compileEnd(ast::ASTNode* block, std::vector<size_t>& endJumps);

        // For the exceptions of `body`; returns the region of its own block.
        Region compileCatch(ast::CatchNode* clause, const Region& body, uint32_t nestingLevel);
        void requireException(ast::CatchNode* clause) const;
        size_t declareCatchVariable(ast::CatchNode* clause);
        void addHandler(const bytecode::ExceptionTableEntry& handler);

        // TryStatementHelper_Finally.cpp.
        static bool hasLoop(ast::ASTNode* node);
        // Returns where an exception enters.
        size_t compileFinally(ast::BlockNode* block, const control::ExceptionContextManager::FinallyEntry& entry,
                              const FinallyLocals& locals);
        void compileExit(control::TryExit exit, const FinallyLocals& locals, ast::BlockNode* block);
        void pushExit(control::TryExit exit, ast::ASTNode* node);
    };
}
