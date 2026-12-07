#include "ObjectInstancePool.hpp"

#include "../value/ObjectInstance.hpp"
#include "../environment/registry/ClassDefinition.hpp"

#include <new>
#include <utility>

namespace value
{
    ObjectInstancePool& ObjectInstancePool::getInstance()
    {
        // Intentional leak: the pool must outlive every shared_ptr<ObjectInstance>
        // whose deleter holds a back-pointer here. Static-local destruction order
        // across translation units is otherwise unsafe.
        static ObjectInstancePool* instance = new ObjectInstancePool();
        return *instance;
    }

    runtimeTypes::klass::ObjectInstance*
    ObjectInstancePool::popOrNull(runtimeTypes::klass::ClassDefinition* classDef)
    {
        ++globalStats.totalAllocations;

        auto& bucket = pools[classDef];
        ++bucket.stats.totalAllocations;

        if (!bucket.slots.empty())
        {
            auto* obj = bucket.slots.back();
            bucket.slots.pop_back();
            ++bucket.stats.poolHits;
            ++globalStats.poolHits;
            bucket.stats.currentPoolSize = bucket.slots.size();
            return obj;
        }

        ++bucket.stats.poolMisses;
        ++globalStats.poolMisses;
        return nullptr;
    }

    void ObjectInstancePool::pushOrDestroy(
        runtimeTypes::klass::ClassDefinition* classDef,
        runtimeTypes::klass::ObjectInstance* obj)
    {
        // MYT-629: no bucket when the class died meanwhile: resetForRecycle
        // can drop the last reference to it, and ~ClassDefinition purges the
        // bucket. Recreating it would key a bucket by a dead class.
        auto found = pools.find(classDef);
        if (found == pools.end())
        {
            ++globalStats.poolDiscards;
            obj->~ObjectInstance();
            ::operator delete(obj);
            return;
        }
        auto& bucket = found->second;

        if (bucket.slots.size() < bucket.maxSize)
        {
            bucket.slots.push_back(obj);
            ++bucket.stats.poolReturns;
            ++globalStats.poolReturns;
            bucket.stats.currentPoolSize = bucket.slots.size();
            if (bucket.stats.currentPoolSize > bucket.stats.maxPoolSize)
            {
                bucket.stats.maxPoolSize = bucket.stats.currentPoolSize;
            }
            return;
        }

        ++bucket.stats.poolDiscards;
        ++globalStats.poolDiscards;
        // Bucket is full: tear down completely.
        obj->~ObjectInstance();
        ::operator delete(obj);
    }

    void ObjectInstancePool::SlotDeleter::operator()(runtimeTypes::klass::ObjectInstance* p) const
    {
        // Recycle path: drop per-instance state but keep the unordered_map
        // bucket arrays so the next acquire on this slot avoids re-allocating
        // them. Field destruction inside resetForRecycle releases child Value
        // bridges and shared_ptr<MethodDefinition> entries; classDefinition
        // is also released. GCTracker holds weak_ptrs that lazily expire on
        // the next cycle-detector pass.
        p->resetForRecycle();
        pool->pushOrDestroy(classDef, p);
    }

    std::shared_ptr<runtimeTypes::klass::ObjectInstance> ObjectInstancePool::acquire(
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef)
    {
        auto* classKey = classDef.get();
        auto* obj = popOrNull(classKey);
        if (obj)
        {
            obj->reinitForRecycle(std::move(classDef), {});
        }
        else
        {
            void* slot = ::operator new(sizeof(runtimeTypes::klass::ObjectInstance));
            obj = ::new (slot) runtimeTypes::klass::ObjectInstance(std::move(classDef));
        }
        return std::shared_ptr<runtimeTypes::klass::ObjectInstance>(
            obj, SlotDeleter{this, classKey});
    }

    std::shared_ptr<runtimeTypes::klass::ObjectInstance> ObjectInstancePool::acquire(
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
        const std::unordered_map<std::string, std::string>& genericBindings)
    {
        auto* classKey = classDef.get();
        auto* obj = popOrNull(classKey);
        if (obj)
        {
            obj->reinitForRecycle(std::move(classDef), genericBindings);
        }
        else
        {
            void* slot = ::operator new(sizeof(runtimeTypes::klass::ObjectInstance));
            obj = ::new (slot) runtimeTypes::klass::ObjectInstance(std::move(classDef), genericBindings);
        }
        return std::shared_ptr<runtimeTypes::klass::ObjectInstance>(
            obj, SlotDeleter{this, classKey});
    }

    runtimeTypes::klass::ObjectInstance* ObjectInstancePool::acquireRaw(
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
        const std::unordered_map<std::string, std::string>& genericBindings)
    {
        auto* classKey = classDef.get();
        auto* obj = popOrNull(classKey);
        if (obj)
        {
            obj->reinitForRecycle(std::move(classDef), genericBindings);
        }
        else
        {
            void* slot = ::operator new(sizeof(runtimeTypes::klass::ObjectInstance));
            obj = ::new (slot) runtimeTypes::klass::ObjectInstance(std::move(classDef), genericBindings);
        }
        return obj;
    }

    void ObjectInstancePool::releaseRaw(runtimeTypes::klass::ObjectInstance* obj)
    {
        if (!obj) return;
        // Snapshot classKey before resetForRecycle nulls it out.
        auto* classKey = const_cast<runtimeTypes::klass::ClassDefinition*>(
            obj->getClassDefinitionRaw());
        obj->resetForRecycle();
        pushOrDestroy(classKey, obj);
    }

    ObjectPoolStats ObjectInstancePool::getGlobalStats() const
    {
        return globalStats;
    }

    void ObjectInstancePool::onClassDestroyed(const runtimeTypes::klass::ClassDefinition* classDef) noexcept
    {
        getInstance().purgeClass(classDef);
    }

    namespace poolhooks
    {
        // MYT-629: called by ~ClassDefinition. A ClassDefinition keyed a
        // bucket here, and a host that reloads scripts, or runs one
        // interpreter after another, kept a bucket of pooled instances for
        // every class that had died.
        void onClassDestroyed(const runtimeTypes::klass::ClassDefinition* classDef) noexcept
        {
            ObjectInstancePool::onClassDestroyed(classDef);
        }
    }

    void ObjectInstancePool::purgeClass(const runtimeTypes::klass::ClassDefinition* classDef) noexcept
    {
        auto found = pools.find(const_cast<runtimeTypes::klass::ClassDefinition*>(classDef));
        if (found == pools.end())
        {
            return;
        }
        // Detach first: destroying a slot must not see the bucket.
        std::vector<runtimeTypes::klass::ObjectInstance*> slots = std::move(found->second.slots);
        pools.erase(found);
        for (auto* obj : slots)
        {
            obj->~ObjectInstance();
            ::operator delete(obj);
        }
    }

    void ObjectInstancePool::clear()
    {
        for (auto& kv : pools)
        {
            for (auto* obj : kv.second.slots)
            {
                obj->~ObjectInstance();
                ::operator delete(obj);
            }
        }
        pools.clear();
        globalStats = ObjectPoolStats{};
    }
}
