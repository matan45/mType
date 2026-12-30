#pragma once
#include <functional>
#include "CompilerContext.hpp"

namespace vm::compiler::visitors
{
    /**
     * `t op= v` is parsed as `t = t op v`, where the read and the store share
     * the nodes of `t`. Compiling them twice would run their effects twice
     * (`a[i++] += 7` moved i by two), so the store keeps what it evaluated and
     * puts one of these in place while the value is compiled: the read then
     * takes the kept parts.
     *
     * A target that may be read again is compiled twice, as if it were written
     * out (`a[i] += 7` needs no temporaries): see isRepeatable.
     */
    class CompoundRead
    {
    public:
        using Emit = std::function<void()>;

        // While this object lives, `emitRead` stands in for compiling `read`.
        CompoundRead(CompilerContext& context, const ast::ASTNode* read, Emit emitRead);
        ~CompoundRead();
        CompoundRead(const CompoundRead&) = delete;
        CompoundRead& operator=(const CompoundRead&) = delete;

        // `read` is the read half of a compound assignment (null for a plain
        // one), and its target must not be compiled a second time.
        static bool needed(ast::ASTNode* read);

        // Emits what stands in for `node`; false when it is to be compiled.
        static bool emitFor(const CompilerContext& ctx, const ast::ASTNode* node);

    private:
        CompilerContext& ctx;
        const ast::ASTNode* read;
        Emit emitRead;
        CompoundRead* outer;  // `a[i++] += (b[j++] += 1)`: put back at the end

        // Reading it twice in a row gives the same value and does nothing
        // else: variables, their fields and elements, and arithmetic on them.
        static bool isRepeatable(ast::ASTNode* node);
        static bool isArithmetic(token::TokenType op);
    };
}
