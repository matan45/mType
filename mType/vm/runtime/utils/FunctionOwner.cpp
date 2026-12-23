#include "FunctionOwner.hpp"

namespace vm::runtime::utils
{
    FunctionOwner findFunctionOwner(const std::string& name,
                                    const bytecode::BytecodeProgram* caller, size_t callerIndex,
                                    const std::vector<const bytecode::BytecodeProgram*>& loadedPrograms)
    {
        if (const auto* own = caller->getFunction(name))
        {
            return {caller, callerIndex, own};
        }
        for (size_t i = 0; i < loadedPrograms.size(); ++i)
        {
            if (const auto* found = loadedPrograms[i]->getFunction(name))
            {
                return {loadedPrograms[i], i, found};
            }
        }
        return {};
    }
}
