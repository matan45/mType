#include "StringCache.hpp"
#include "InternedString.hpp"
#include "StringPool.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../constants/StdlibContract.hpp"

namespace value
{
    namespace stdlib = ::constants::stdlib;

    StringCache& StringCache::getInstance()
    {
        // MYT-629: intentionally leaked. Entries hold InternedStrings, which
        // must not be released into StringPool (a function-local static)
        // after it is destroyed at process exit.
        static StringCache* instance = new StringCache();
        return *instance;
    }

    void StringCache::initialize()
    {
        auto& instance = getInstance();
        instance.initialized_ = true;
    }

    std::shared_ptr<runtimeTypes::klass::ObjectInstance> StringCache::createCachedString(
        const std::string& value,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> stringClassDef)
    {
        if (!stringClassDef)
        {
            return nullptr;
        }
        auto instance = std::make_shared<runtimeTypes::klass::ObjectInstance>(
            stringClassDef,
            std::unordered_map<std::string, std::string>{});
        instance->setField(stdlib::box::VALUE, value);
        return instance;
    }

    std::shared_ptr<runtimeTypes::klass::ObjectInstance> StringCache::getString(
        const std::string& value,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> stringClassDef)
    {
        auto& instance = getInstance();
        if (!instance.initialized_)
        {
            initialize();
        }

        // MYT-613: an entry made for another interpreter's (or a reloaded
        // program's) String class is replaced; see IntegerCache::getInt.
        const auto foreign = [&stringClassDef](const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& box)
        {
            return box && stringClassDef && box->getClassDefinitionRaw() != stringClassDef.get();
        };

        if (value.empty())
        {
            if (foreign(instance.emptyInstance_))
            {
                instance.emptyInstance_.reset();
            }
            if (!instance.emptyInstance_ && stringClassDef)
            {
                instance.emptyInstance_ = createCachedString(value, stringClassDef);
            }
            return instance.emptyInstance_;
        }

        // StringPool gates by length (MIN/MAX_INTERN_LENGTH). If it returns
        // an empty handle, the content is out of intern range — fall back
        // to a fresh allocation rather than caching by std::string content
        // (which would duplicate the pool's eligibility logic).
        auto interned = StringPool::getInstance().intern(value);
        if (interned.empty()) return nullptr;
        const size_t id = interned.getPoolId();

        auto it = instance.cache_.find(id);
        if (it != instance.cache_.end())
        {
            if (foreign(it->second.box))
            {
                it->second.box = createCachedString(value, stringClassDef);
            }
            return it->second.box;
        }

        if (!stringClassDef) return nullptr;
        auto created = createCachedString(value, stringClassDef);
        if (!created) return nullptr;

        if (instance.cache_.size() >= kMaxEntries)
        {
            const size_t evictId = instance.insertOrder_.front();
            instance.cache_.erase(evictId);
            instance.insertOrder_.pop_front();
        }
        instance.cache_.emplace(id, Entry{std::move(interned), created});
        instance.insertOrder_.push_back(id);
        return created;
    }

    void StringCache::clear()
    {
        auto& instance = getInstance();
        instance.emptyInstance_.reset();
        instance.cache_.clear();
        instance.insertOrder_.clear();
        instance.initialized_ = false;
    }
}
