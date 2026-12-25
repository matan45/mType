#include "KeptArguments.hpp"

namespace vm::compiler::visitors
{
    KeptArguments::KeptArguments(CompilerContext& ctx, size_t count, ast::ASTNode* call)
    {
        for (size_t i = 0; i < count; ++i)
        {
            slots.push_back(std::make_unique<TemporaryLocal>(ctx, "$argument" + std::to_string(i), call));
            slots.back()->keep();
        }
    }

    KeptArguments::~KeptArguments()
    {
        // The slot taken last is given back first.
        while (!slots.empty()) slots.pop_back();
    }

    void KeptArguments::load() const
    {
        for (auto slot = slots.rbegin(); slot != slots.rend(); ++slot)
        {
            (*slot)->load();
        }
    }
}
