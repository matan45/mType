#include "MethodResolver.hpp"
#include <cstddef>
#include "../context/ExecutionContext.hpp"
#include "../VirtualMachine.hpp"

namespace vm::runtime::utils
{
    MethodResolution MethodResolver::resolve(
        const std::string& qualifiedName,
        const bytecode::BytecodeProgram* currentProgram,
        const std::vector<const bytecode::BytecodeProgram*>* loadedPrograms,
        size_t currentProgramIndex)
    {
        MethodResolution result;
        result.qualifiedName = qualifiedName;
        result.programIndex = currentProgramIndex;
        result.program = currentProgram;
        if (!currentProgram)
        {
            return result;
        }

        result.funcMetadata = currentProgram->getFunction(qualifiedName);
        if (result.funcMetadata || !loadedPrograms)
        {
            return result;
        }

        for (size_t i = 0; i < loadedPrograms->size(); ++i)
        {
            const auto* library = (*loadedPrograms)[i];
            if (const auto* function = library ? library->getFunction(qualifiedName) : nullptr)
            {
                result.funcMetadata = function;
                result.program = library;
                result.programIndex = i;
                return result;
            }
        }
        return result;
    }

    MethodResolution MethodResolver::resolve(
        const std::string& qualifiedName,
        const ExecutionContext& context,
        const VirtualMachine& vm)
    {
        const size_t startIndex = context.callStack.empty()
            ? 0 : context.callStack.back().programIndex;
        return resolve(qualifiedName, context.program, &vm.getLoadedPrograms(), startIndex);
    }
}
