#pragma once
#include <memory>
#include <unordered_map>
#include <vector>
#include "InlineCacheTypes.hpp"
#include "../../bytecode/SiteKey.hpp"

namespace vm::jit::ic
{
    // Keyed by site (MYT-719): the programs of a VM share one table.
    class InlineCacheTable
    {
    public:
        InlineCacheTable() = default;

        // Field IC access
        FieldInlineCache& getFieldIC(bytecode::SiteKey site);
        bool hasFieldIC(bytecode::SiteKey site) const;

        // Method IC access
        MethodInlineCache& getMethodIC(bytecode::SiteKey site);
        bool hasMethodIC(bytecode::SiteKey site) const;

        // Type feedback access
        TypeFeedback& getTypeFeedback(bytecode::SiteKey site);
        bool hasTypeFeedback(bytecode::SiteKey site) const;

        // Invalidate all caches (e.g., on class redefinition)
        void invalidateAll();

        // MYT-315: zero every MethodICEntry.cachedJit that points to `evictedJit`.
        // Must be called whenever JitCodeCache::invalidate releases a
        // JitFunction's native code page — failing to do so leaves IC entries
        // holding dangling function pointers that the JIT direct-call emitter
        // would call into. The argument is `const void*` because MethodICEntry
        // stores the pointer opaquely; the caller passes the raw JitFunction
        // value reinterpret-cast to `const void*`.
        void clearCachedJitForFunction(const void* evictedJit);

        // Clear everything
        void clear();

        // MYT-719: empties the table like clear(), but keeps the entries alive
        // until releaseRetired(): a compiled caller up the native stack can
        // hold a reference into one.
        void retireAll();
        void releaseRetired() { retired.clear(); }

    private:
        template <typename Cache>
        using SiteMap = std::unordered_map<bytecode::SiteKey, Cache, bytecode::SiteKeyHash>;
        struct Tables
        {
            SiteMap<FieldInlineCache> fieldCaches;
            SiteMap<MethodInlineCache> methodCaches;
            SiteMap<TypeFeedback> typeFeedbackMap;
        };

        Tables tables;
        std::vector<std::unique_ptr<Tables>> retired;
    };
}
