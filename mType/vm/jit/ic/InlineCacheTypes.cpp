#include "InlineCacheTypes.hpp"
#include <memory>
#include <utility>
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::jit::ic
{
    // MYT-745: an entry is found by the address of its class. An unloaded class
    // goes with its last object, which no cache notices, and a class loaded
    // later may get the address: neither cache takes one.

    bool FieldInlineCache::addEntry(const runtimeTypes::klass::ClassDefinition* shape, size_t fieldIndex,
                                    bool isFinal)
    {
        if (shape->isUnloaded())
        {
            return false;
        }
        // Check for duplicate — shape already cached
        if (lookup(shape) != nullptr)
        {
            return true;  // Already present, no-op
        }

        if (entryCount >= IC_MAX_POLYMORPHIC_ENTRIES)
        {
            state = ICState::MEGAMORPHIC;
            return false;
        }

        entries[entryCount] = {shape, fieldIndex, isFinal};
        ++entryCount;
        state = entryCount == 1 ? ICState::MONOMORPHIC : ICState::POLYMORPHIC;
        return true;
    }

    bool MethodInlineCache::addEntry(const MethodICEntry& entry)
    {
        if (entry.shape->isUnloaded())
        {
            return false;
        }
        // Check for duplicate — shape already cached
        if (lookup(entry.shape) != nullptr)
        {
            return true;  // Already present, no-op
        }

        if (entryCount >= IC_MAX_POLYMORPHIC_ENTRIES)
        {
            // Phase 2c: route to the wide tier instead of capitulating.
            // State remains MEGAMORPHIC so the dispatcher knows to take
            // the wide-probe path, but the entry is preserved and future
            // calls of the same shape still hit a fast cached dispatch.
            state = ICState::MEGAMORPHIC;
            if (!wide) wide = std::make_unique<WideMethodICTable>();
            return wide->addEntry(entry);
        }

        entries[entryCount] = entry;
        ++entryCount;
        state = entryCount == 1 ? ICState::MONOMORPHIC : ICState::POLYMORPHIC;
        return true;
    }

    void MethodInlineCache::forgetUnloaded()
    {
        MethodInlineCache kept;  // addEntry refuses the others
        for (uint8_t i = 0; i < entryCount; ++i)
        {
            kept.addEntry(entries[i]);
        }
        if (wide)
        {
            for (const auto& entry : wide->entries)
            {
                if (entry.shape) kept.addEntry(entry);
            }
        }
        *this = std::move(kept);
    }
}
