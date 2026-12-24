#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "StaticFieldBinding.hpp"

namespace vm::runtime::utils
{
    /**
     * MYT-738: the static fields of one program, each looked up once for its
     * name (the index of "Class::field" in the constant pool). Both tiers
     * read them here on every access.
     *
     * A binding holds for one revision of the class registry: a class that is
     * registered, replaced or removed may change what a name means. A name
     * that is not found is not remembered, so its class may still come.
     */
    class StaticFieldBindings
    {
    public:
        // The field that the instruction at `ip` names; throws what
        // StaticFieldBinding::resolve does. Valid until the next call.
        static const StaticFieldBinding& at(const environment::registry::ClassRegistry& classes,
                                            const bytecode::BytecodeProgram& program, size_t ip);

    private:
        struct Entry
        {
            StaticFieldBinding binding;
            uint64_t classRevision = 0;
        };

        // The current entry for a constant, or null.
        const Entry* find(size_t constant, uint64_t classRevision) const;

        std::vector<std::unique_ptr<Entry>> entries;  // by constant index
    };
}
