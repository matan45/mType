#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include "CompilerContext.hpp"
#include "TemporaryLocal.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * The end of a for-each over an iterator: calls the iterator's close(),
     * also when a return leaves the loop. The value of that return is computed
     * first and waits in a local; close() then runs outside the try statements
     * in the loop's body and inside the ones around the loop. An exception
     * out of the loop closes the iterator there too, and goes on whatever
     * close() does.
     */
    class IteratorClose
    {
    public:
        // Before the loop variable is declared. The local `iteratorSlot` may
        // hold null: nothing to close.
        IteratorClose(CompilerContext& context, size_t iteratorSlot, ast::ForEachNode* node);

        // Enters the loop: from here on a return comes through finish().
        void enterLoop(size_t loopStart, size_t continueTarget) const;

        // Leaves the loop, where its last round and a `break` go on.
        // `noIterator` is a jump taken when there is nothing to close.
        void finish(std::optional<size_t> noIterator = std::nullopt) const;

    private:
        CompilerContext& ctx;
        ast::ForEachNode* node;
        size_t iteratorSlot;    // frame-relative
        TemporaryLocal result;  // of a return in the loop

        void emitClose() const;
        // An exception in [loopStart, loopEnd), at `level` of the try statements.
        void compileThrown(size_t loopStart, size_t loopEnd, uint32_t level) const;
    };
}
