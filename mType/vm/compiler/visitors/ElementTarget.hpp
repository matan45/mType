#pragma once
#include <functional>
#include <optional>
#include "CompilerContext.hpp"
#include "CompoundRead.hpp"
#include "TemporaryLocal.hpp"

namespace vm::compiler::visitors
{
    /**
     * The target of a store into an array element (`a[i] = v`, `a[i].f = v`
     * and their compound forms). The caller compiles the array and the index
     * and leaves them on the stack for the store. A compound assignment whose
     * target must be evaluated once also keeps both for its read.
     */
    class ElementTarget
    {
    public:
        using Emit = std::function<void()>;

        // `read` is the read half of a compound assignment (null for a plain
        // one); `emitGet` reads the element with [array, index] on the stack.
        ElementTarget(CompilerContext& context, ast::ASTNode* assignment, ast::ASTNode* read, Emit emitGet);
        ElementTarget(const ElementTarget&) = delete;
        ElementTarget& operator=(const ElementTarget&) = delete;

        // To be called when the array, and then the index, is on the stack.
        void keepArray() const;
        void keepIndex() const;

        // `emitSet` consumes [array, index, value]. Where something reads the
        // assignment (`x = a[i] = 5`), the value is left on the stack.
        void emitStore(const Emit& emitSet) const;

    private:
        CompilerContext& ctx;
        ast::ASTNode* assignment;
        std::optional<TemporaryLocal> array;
        std::optional<TemporaryLocal> index;
        std::optional<CompoundRead> compoundRead;
    };
}
