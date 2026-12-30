#pragma once

#include "../base/BytecodePass.hpp"

namespace vm::optimization::passes
{
    /**
     * Fuses LOAD_LOCAL X, ARRAY_LENGTH into ARRAY_LENGTH_LOCAL X, saving one
     * stack push/pop per access in tight loops over local-rooted arrays.
     *
     * Extracted from BytecodeCompiler.cpp::fuseLocalArrayOps.
     */
    class LocalArrayFusionPass : public base::BytecodePass
    {
    public:
        LocalArrayFusionPass();

        void optimize(bytecode::BytecodeProgram& program,
                      base::BytecodeOptimizationContext& context) override;

        std::string getDescription() const override
        {
            return "Fuse LOAD_LOCAL + ARRAY_LENGTH into ARRAY_LENGTH_LOCAL";
        }
    };
}
