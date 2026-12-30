#pragma once
#include <cstddef>
#include <memory>
#include <vector>
#include "TemporaryLocal.hpp"

namespace vm::compiler::visitors
{
    /**
     * The arguments of a call, evaluated before its receiver is read: takes
     * them off the stack into temporaries, and puts them back above it.
     */
    class KeptArguments
    {
    public:
        // The `count` topmost values.
        KeptArguments(CompilerContext& ctx, size_t count, ast::ASTNode* call);
        ~KeptArguments();
        KeptArguments(const KeptArguments&) = delete;
        KeptArguments& operator=(const KeptArguments&) = delete;

        void load() const;

    private:
        std::vector<std::unique_ptr<TemporaryLocal>> slots;  // the last argument first
    };
}
