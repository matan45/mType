#include "UnreachableCode.hpp"
#include <utility>

namespace vm::compiler::visitors
{
    UnreachableCode::UnreachableCode(CompilerContext& context, Locals keep)
        : ctx(context)
        , program(context.program.checkpoint(context.functionFrameManager.getCurrentFunctionName()))
        , loops(context.loopManager)
        , switches(context.switchManager)
        , tries(context.exceptionManager)
        , nullFacts(context.nullNarrowing)
    {
        ctx.nullNarrowing.enterUnreachable();
        if (keep == Locals::TAKEN_BACK && ctx.functionFrameManager.isInFunction())
        {
            locals = SavedLocals{ctx.variableTracker, ctx.functionFrameManager.currentFrame().maxLocalSlot};
        }
    }

    UnreachableCode::~UnreachableCode()
    {
        ctx.program.takeBack(std::move(program));
        ctx.loopManager = std::move(loops);
        ctx.switchManager = std::move(switches);
        ctx.exceptionManager = std::move(tries);
        ctx.nullNarrowing = std::move(nullFacts);
        if (locals)
        {
            ctx.variableTracker = std::move(locals->variables);
            ctx.functionFrameManager.currentFrame().maxLocalSlot = locals->maxLocalSlot;
        }
    }
}
