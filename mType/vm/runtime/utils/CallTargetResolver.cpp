#include "CallTargetResolver.hpp"
#include <cstddef>

namespace vm::runtime::utils
{
    namespace
    {
        struct SearchedProgram
        {
            const bytecode::BytecodeProgram* program;
            size_t index;
            bool cacheable;
        };

        std::vector<SearchedProgram> searchOrder(const bytecode::BytecodeProgram* mainProgram,
                                                 const std::vector<const bytecode::BytecodeProgram*>& loaded)
        {
            std::vector<SearchedProgram> order;
            order.reserve(loaded.size() + 1);
            bool mainListed = false;
            for (size_t i = 0; i < loaded.size(); ++i)
            {
                if (!loaded[i]) continue;
                order.push_back({loaded[i], i, true});
                mainListed = mainListed || loaded[i] == mainProgram;
            }
            // A script run without registering its program (VirtualMachine::
            // execute) has no loaded programs: its frames use index 0, which
            // resolves to the main program. Otherwise index 0 names another
            // program, so a main program missing from the list is searched
            // last and its matches are not cached.
            if (mainProgram && !mainListed)
            {
                order.push_back({mainProgram, 0, loaded.empty()});
            }
            return order;
        }
    }

    std::optional<FunctionMatch> CallTargetResolver::find(const bytecode::BytecodeProgram* mainProgram,
                                                          const std::vector<const bytecode::BytecodeProgram*>& loadedPrograms,
                                                          std::span<const std::string> names)
    {
        const auto order = searchOrder(mainProgram, loadedPrograms);
        for (const auto& searched : order)
        {
            for (const auto& name : names)
            {
                if (name.empty()) continue;
                if (const auto* function = searched.program->getFunction(name))
                {
                    return FunctionMatch{searched.program, searched.index, function, name, searched.cacheable};
                }
            }
        }
        return std::nullopt;
    }
}
