#include "ElementTarget.hpp"
#include <utility>

namespace vm::compiler::visitors
{
    ElementTarget::ElementTarget(CompilerContext& context, ast::ASTNode* node, ast::ASTNode* read, Emit emitGet)
        : ctx(context), assignment(node)
    {
        if (!CompoundRead::needed(read))
        {
            return;
        }
        array.emplace(ctx, "$target_array", assignment);
        index.emplace(ctx, "$target_index", assignment);
        compoundRead.emplace(ctx, read, [this, emitGet = std::move(emitGet)] {
            array->load();
            index->load();
            emitGet();
        });
    }

    void ElementTarget::keepArray() const
    {
        if (array)
        {
            array->store();
        }
    }

    void ElementTarget::keepIndex() const
    {
        if (index)
        {
            index->store();
        }
    }

    void ElementTarget::emitStore(const Emit& emitSet) const
    {
        if (ctx.currentStatement == assignment)
        {
            emitSet();
            return;
        }
        const TemporaryLocal value(ctx, "$stored_value", assignment);
        value.store();
        emitSet();
        value.load();
    }
}
