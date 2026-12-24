#include "StaticFieldBindings.hpp"
#include <utility>
#include "../../../environment/registry/ClassRegistry.hpp"

namespace vm::runtime::utils
{
    const StaticFieldBindings::Entry* StaticFieldBindings::find(size_t constant, uint64_t classRevision) const
    {
        if (constant >= entries.size()) return nullptr;
        const Entry* entry = entries[constant].get();
        return entry && entry->classRevision == classRevision ? entry : nullptr;
    }

    const StaticFieldBinding& StaticFieldBindings::at(const environment::registry::ClassRegistry& classes,
                                                      const bytecode::BytecodeProgram& program, size_t ip)
    {
        const auto& instruction = program.getInstruction(ip);
        auto& bindings = program.staticFieldBindings;
        if (bindings && instruction.hasOperands())
        {
            const Entry* entry = bindings->find(instruction.inlineOperands[0], classes.getRevision());
            if (entry) return entry->binding;
        }

        auto bound = std::make_unique<Entry>(
            Entry{StaticFieldBinding::resolve(classes, program, ip), classes.getRevision()});
        if (!bindings) bindings = std::make_shared<StaticFieldBindings>();
        const size_t constant = instruction.inlineOperands[0];
        if (constant >= bindings->entries.size()) bindings->entries.resize(constant + 1);
        bindings->entries[constant] = std::move(bound);
        return bindings->entries[constant]->binding;
    }
}
