#include "InlineCacheTable.hpp"
#include <cstdint>
#include <memory>
#include <utility>

namespace vm::jit::ic
{
    FieldInlineCache& InlineCacheTable::getFieldIC(bytecode::SiteKey site)
    {
        return tables.fieldCaches[site];
    }

    bool InlineCacheTable::hasFieldIC(bytecode::SiteKey site) const
    {
        return tables.fieldCaches.count(site) > 0;
    }

    MethodInlineCache& InlineCacheTable::getMethodIC(bytecode::SiteKey site)
    {
        return tables.methodCaches[site];
    }

    bool InlineCacheTable::hasMethodIC(bytecode::SiteKey site) const
    {
        return tables.methodCaches.count(site) > 0;
    }

    TypeFeedback& InlineCacheTable::getTypeFeedback(bytecode::SiteKey site)
    {
        return tables.typeFeedbackMap[site];
    }

    bool InlineCacheTable::hasTypeFeedback(bytecode::SiteKey site) const
    {
        return tables.typeFeedbackMap.count(site) > 0;
    }

    void InlineCacheTable::clearCachedJitForFunction(const void* evictedJit)
    {
        if (!evictedJit) return;
        clearCachedJit(tables, evictedJit);
        for (const auto& old : retired) clearCachedJit(*old, evictedJit);
    }

    void InlineCacheTable::clearCachedJit(Tables& tables, const void* evictedJit)
    {
        for (auto& [site, cache] : tables.methodCaches)
        {
            for (uint8_t i = 0; i < cache.entryCount; ++i)
            {
                if (cache.entries[i].cachedJit == evictedJit)
                {
                    cache.entries[i].cachedJit = nullptr;
                }
            }
            // Phase 2c: walk the wide tier for the evicted JitFunction too.
            if (cache.wide) cache.wide->clearCachedJitForFunction(evictedJit);
        }
    }

    void InlineCacheTable::retireAll()
    {
        for (auto& [site, cache] : tables.methodCaches) cache.forgetUnloaded();
        retired.push_back(std::make_unique<Tables>(std::exchange(tables, Tables{})));
    }
}
