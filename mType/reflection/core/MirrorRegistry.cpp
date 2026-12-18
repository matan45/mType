#include "MirrorRegistry.hpp"
#include "InvocationPlan.hpp"
#include <functional>
#include <utility>

namespace reflection
{
    namespace
    {
        inline size_t hashCombine(size_t seed, size_t value)
        {
            return seed ^ (value + 0x9e3779b97f4a7c15ull + (seed << 6) + (seed >> 2));
        }

        // MYT-558: keyed by the declaring view (a constructor's is the class
        // it instantiates, MYT-551): Box, Box<Int> and Box<String> each have
        // their own mirror of one definition.
        template<typename Record, typename Definition>
        MemberKey keyOf(const Record& record, const Definition& definition)
        {
            return MemberKey{record.declaringClass, definition.get()};
        }

        template<typename Record>
        bool declaredBy(const Record& record, const std::unordered_set<int64_t>& classes)
        {
            return classes.count(record.declaringClass) || classes.count(record.openDeclaringClass);
        }
    }

    size_t MirrorRegistry::QueryHash::operator()(const Query& query) const
    {
        size_t seed = std::hash<int64_t>{}(query.queriedClass);
        seed = hashCombine(seed, std::hash<size_t>{}(query.paramCount));
        seed = hashCombine(seed, std::hash<bool>{}(query.declaredOnly));
        return hashCombine(seed, std::hash<std::string>{}(query.name));
    }

    int64_t MirrorRegistry::find(const MemberKey& key) const
    {
        auto it = idsByKey.find(key);
        return it != idsByKey.end() ? it->second : -1;
    }

    void MirrorRegistry::addField(int64_t id, FieldMirror record)
    {
        idsByKey[keyOf(record, record.field)] = id;
        fields.emplace(id, std::move(record));
    }

    void MirrorRegistry::addMethod(int64_t id, MethodMirror record)
    {
        idsByKey[keyOf(record, record.method)] = id;
        methods.emplace(id, std::move(record));
    }

    void MirrorRegistry::addConstructor(int64_t id, ConstructorMirror record)
    {
        idsByKey[keyOf(record, record.constructor)] = id;
        constructors.emplace(id, std::move(record));
    }

    const FieldMirror* MirrorRegistry::field(int64_t id) const
    {
        auto it = fields.find(id);
        return it != fields.end() ? &it->second : nullptr;
    }

    const MethodMirror* MirrorRegistry::method(int64_t id) const
    {
        auto it = methods.find(id);
        return it != methods.end() ? &it->second : nullptr;
    }

    const ConstructorMirror* MirrorRegistry::constructor(int64_t id) const
    {
        auto it = constructors.find(id);
        return it != constructors.end() ? &it->second : nullptr;
    }

    value::Value* MirrorRegistry::mirrorSlot(int64_t id)
    {
        if (auto it = fields.find(id); it != fields.end()) return &it->second.mirror;
        if (auto it = methods.find(id); it != methods.end()) return &it->second.mirror;
        if (auto it = constructors.find(id); it != constructors.end()) return &it->second.mirror;
        return nullptr;
    }

    void MirrorRegistry::clearMirrors()
    {
        for (auto& [id, record] : fields) record.mirror = value::Value();
        for (auto& [id, record] : methods) record.mirror = value::Value();
        for (auto& [id, record] : constructors) record.mirror = value::Value();
    }

    void MirrorRegistry::erase(int64_t id)
    {
        if (auto it = fields.find(id); it != fields.end())
        {
            idsByKey.erase(keyOf(it->second, it->second.field));
            fields.erase(it);
        }
        else if (auto mit = methods.find(id); mit != methods.end())
        {
            idsByKey.erase(keyOf(mit->second, mit->second.method));
            methods.erase(mit);
        }
        else if (auto cit = constructors.find(id); cit != constructors.end())
        {
            idsByKey.erase(keyOf(cit->second, cit->second.constructor));
            constructors.erase(cit);
        }
        else
        {
            return;
        }
        dropQueryCache();
    }

    void MirrorRegistry::collectDeclaredBy(const std::unordered_set<int64_t>& classes,
                                           std::vector<int64_t>& out) const
    {
        for (const auto& [id, record] : fields)
        {
            if (declaredBy(record, classes)) out.push_back(id);
        }
        for (const auto& [id, record] : methods)
        {
            if (declaredBy(record, classes)) out.push_back(id);
        }
        for (const auto& [id, record] : constructors)
        {
            if (declaredBy(record, classes)) out.push_back(id);
        }
    }

    void MirrorRegistry::forgetInvocationTargets()
    {
        for (auto& [id, record] : methods)
        {
            if (record.invocation) record.invocation->forgetTarget();
        }
        for (auto& [id, record] : constructors)
        {
            if (record.invocation) record.invocation->forgetTarget();
        }
    }

    size_t MirrorRegistry::size() const
    {
        return fields.size() + methods.size() + constructors.size();
    }

    void MirrorRegistry::clear()
    {
        fields.clear();
        methods.clear();
        constructors.clear();
        idsByKey.clear();
        dropQueryCache();
    }

    int64_t MirrorRegistry::lookup(const std::unordered_map<Query, int64_t, QueryHash>& cache, const Query& query)
    {
        auto it = cache.find(query);
        return it != cache.end() ? it->second : -1;
    }

    int64_t MirrorRegistry::cachedField(int64_t queriedClass, const std::string& name, bool declaredOnly) const
    {
        return lookup(fieldQueries, Query{queriedClass, 0, declaredOnly, name});
    }

    void MirrorRegistry::cacheField(int64_t queriedClass, const std::string& name, bool declaredOnly, int64_t id)
    {
        fieldQueries[Query{queriedClass, 0, declaredOnly, name}] = id;
    }

    int64_t MirrorRegistry::cachedMethod(int64_t queriedClass, const std::string& name, size_t paramCount,
                                         bool declaredOnly) const
    {
        return lookup(methodQueries, Query{queriedClass, paramCount, declaredOnly, name});
    }

    void MirrorRegistry::cacheMethod(int64_t queriedClass, const std::string& name, size_t paramCount,
                                     bool declaredOnly, int64_t id)
    {
        methodQueries[Query{queriedClass, paramCount, declaredOnly, name}] = id;
    }

    int64_t MirrorRegistry::cachedConstructor(int64_t queriedClass, const std::string& key, size_t paramCount,
                                              bool declaredOnly) const
    {
        return lookup(constructorQueries, Query{queriedClass, paramCount, declaredOnly, key});
    }

    void MirrorRegistry::cacheConstructor(int64_t queriedClass, const std::string& key, size_t paramCount,
                                          bool declaredOnly, int64_t id)
    {
        constructorQueries[Query{queriedClass, paramCount, declaredOnly, key}] = id;
    }

    int64_t MirrorRegistry::cachedView(int64_t queriedClass, int64_t openDeclaring) const
    {
        auto it = views.find(ViewKey{queriedClass, openDeclaring});
        return it != views.end() ? it->second : -1;
    }

    void MirrorRegistry::cacheView(int64_t queriedClass, int64_t openDeclaring, int64_t view)
    {
        views[ViewKey{queriedClass, openDeclaring}] = view;
    }

    size_t MirrorRegistry::ViewKeyHash::operator()(const ViewKey& key) const
    {
        return hashCombine(std::hash<int64_t>{}(key.queriedClass), std::hash<int64_t>{}(key.openDeclaring));
    }

    void MirrorRegistry::dropQueryCache()
    {
        fieldQueries.clear();
        methodQueries.clear();
        constructorQueries.clear();
        views.clear();
    }
}
