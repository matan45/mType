#pragma once
#include <memory>
#include <unordered_map>
#include <vector>
#include "InlineCacheTypes.hpp"
#include "../../bytecode/SiteKey.hpp"

namespace vm::jit::ic
{
    // Keyed by site (MYT-719): the programs of a VM share one table.
    //
    // Compiled code holds the address of its sites' caches (MYT-745). A cache
    // keeps its address while the table grows, and it must live as long as the
    // code: caches and compiled code are retired and released together, by
    // VirtualMachine::dropCompiledState and releaseRetiredState.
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

        // Resets all caches where they are (e.g., on class redefinition)
        void invalidateAll();

        // MYT-315: zero every MethodICEntry.cachedJit that points to `evictedJit`.
        // Must be called whenever JitCodeCache::invalidate releases a
        // JitFunction's native code page — failing to do so leaves IC entries
        // holding dangling function pointers that the JIT direct-call emitter
        // would call into. The argument is `const void*` because MethodICEntry
        // stores the pointer opaquely; the caller passes the raw JitFunction
        // value reinterpret-cast to `const void*`. Retired caches count too:
        // retired code that still runs may have looked the function up since.
        void clearCachedJitForFunction(const void* evictedJit);

        // MYT-719: empties the table, but keeps the caches alive until
        // releaseRetired(): compiled code up the native stack uses them. They
        // forget the methods of classes that were unloaded (MYT-745).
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

        static void clearCachedJit(Tables& tables, const void* evictedJit);

        Tables tables;
        std::vector<std::unique_ptr<Tables>> retired;
    };
}
