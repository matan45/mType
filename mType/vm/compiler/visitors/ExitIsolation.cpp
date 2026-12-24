#include "ExitIsolation.hpp"
#include <utility>

namespace vm::compiler::visitors
{
    ExitIsolation::ExitIsolation(CompilerContext& context)
        : ctx(context)
    {
        std::swap(ctx.loopManager, loops);
        std::swap(ctx.switchManager, switches);
        std::swap(ctx.exceptionManager, tries);
    }

    ExitIsolation::~ExitIsolation()
    {
        std::swap(ctx.loopManager, loops);
        std::swap(ctx.switchManager, switches);
        std::swap(ctx.exceptionManager, tries);
    }
}
