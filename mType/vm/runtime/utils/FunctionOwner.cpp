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
        // MYT-718: a library's call names a library's function. The main
        // program (index 0), which may have its own of that name, comes last.
        const size_t first = callerIndex == 0 ? 0 : 1;
        for (size_t n = 0; n < loadedPrograms.size(); ++n)
        {
            const size_t i = (first + n) % loadedPrograms.size();
            if (const auto* found = loadedPrograms[i]->getFunction(name))
            {
                return {loadedPrograms[i], i, found};
            }
        }
        return {};
    }
}
