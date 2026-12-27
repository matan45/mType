#include "FunctionOwner.hpp"
#include "ErrorLocationHelper.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        // MYT-754: a native the compiler knew has an entry without code. Callers
        // ask the native registry first, so here that native is gone.
        const bytecode::BytecodeProgram::FunctionMetadata* scriptFunction(const bytecode::BytecodeProgram& program,
                                                                          const std::string& name)
        {
            const auto* found = program.getFunction(name);
            return found && !found->isNative ? found : nullptr;
        }

        // The same for a library compiled anew since the call was: a `?` inside
        // a type argument, the only one a call name has, does not count then.
        FunctionOwner changedFunction(const std::string& name,
                                      const std::vector<const bytecode::BytecodeProgram*>& loadedPrograms)
        {
            if (name.find('<') == std::string::npos)
            {
                return {};
            }
            for (size_t i = 0; i < loadedPrograms.size(); ++i)
            {
                const auto* found = loadedPrograms[i]->findFunctionIgnoringNullability(name);
                if (found && !found->isNative)
                {
                    return {loadedPrograms[i], i, found};
                }
            }
            return {};
        }
    }

    FunctionOwner findFunctionOwner(const std::string& name,
                                    const bytecode::BytecodeProgram* caller, size_t callerIndex,
                                    const std::vector<const bytecode::BytecodeProgram*>& loadedPrograms)
    {
        if (const auto* own = scriptFunction(*caller, name))
        {
            return {caller, callerIndex, own};
        }
        // MYT-718: a library's call names a library's function. The main
        // program (index 0), which may have its own of that name, comes last.
        const size_t first = callerIndex == 0 ? 0 : 1;
        for (size_t n = 0; n < loadedPrograms.size(); ++n)
        {
            const size_t i = (first + n) % loadedPrograms.size();
            if (const auto* found = scriptFunction(*loadedPrograms[i], name))
            {
                return {loadedPrograms[i], i, found};
            }
        }
        return changedFunction(name, loadedPrograms);
    }

    void throwFunctionNotFound(const std::string& name, const std::shared_ptr<environment::Environment>& env)
    {
        ErrorLocationHelper::throwUserException(env, "IllegalStateException", "Function not found: " + name);
    }
}
