#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "MirrorRecords.hpp"

namespace reflection
{
    /**
     * @brief MYT-542: the member mirrors of one ReflectionContext
     *
     * Identity: one record per (declaring class, definition), looked up by
     * MemberKey, stored under the id the context issued for it; a
     * constructor is keyed by the class it instantiates (MYT-551). The registry
     * never issues ids; ReflectionContext does, and keeps the handle-kind
     * table and the stale-id checks.
     *
     * Query cache: (queried class handle, name, arity, declared/public) ->
     * member id, so a repeated Class.getMethod(...) costs one hash lookup.
     * It caches the answer of a lookup, not identity: two queries through
     * different classes may cache the same id. Erasing any record drops the
     * whole cache (unload is rare), so it never holds an erased id.
     */
    class MirrorRegistry
    {
    public:
        // ========== Identity ==========

        /// The id of the record with `key`, or -1.
        int64_t find(const MemberKey& key) const;

        void addField(int64_t id, FieldMirror record);
        void addMethod(int64_t id, MethodMirror record);
        void addConstructor(int64_t id, ConstructorMirror record);

        /// The record of `id`, or nullptr.
        const FieldMirror* field(int64_t id) const;
        const MethodMirror* method(int64_t id) const;
        const ConstructorMirror* constructor(int64_t id) const;

        /// MYT-543: the canonical-object slot of member `id`, or nullptr.
        value::Value* mirrorSlot(int64_t id);

        /// MYT-543: empties every record's canonical-object slot.
        void clearMirrors();

        /// Removes the record of `id` (if any) and drops the query cache.
        void erase(int64_t id);

        /// Appends the ids of the records whose declaring view or open
        /// declaring class is in `classes` (MYT-558: a view of Box<Foo> goes
        /// with Foo, every view of Box with Box).
        void collectDeclaredBy(const std::unordered_set<int64_t>& classes, std::vector<int64_t>& out) const;

        /// MYT-550: drops every record's cached call target (a class went away).
        void forgetInvocationTargets();

        size_t size() const;
        void clear();

        // ========== Query cache ==========

        int64_t cachedField(int64_t queriedClass, const std::string& name, bool declaredOnly) const;
        void cacheField(int64_t queriedClass, const std::string& name, bool declaredOnly, int64_t id);

        int64_t cachedMethod(int64_t queriedClass, const std::string& name, size_t paramCount,
                             bool declaredOnly) const;
        void cacheMethod(int64_t queriedClass, const std::string& name, size_t paramCount,
                         bool declaredOnly, int64_t id);

        // `key`: empty for a lookup by arity, the parameter types for one by
        // types (MYT-551); a method query by types keeps them in its name.
        int64_t cachedConstructor(int64_t queriedClass, const std::string& key, size_t paramCount,
                                  bool declaredOnly) const;
        void cacheConstructor(int64_t queriedClass, const std::string& key, size_t paramCount, bool declaredOnly,
                              int64_t id);

        // MYT-558: the declaring view of a member of `openDeclaring` (an open
        // class or interface handle) reached through `queriedClass`; -1 when
        // not computed yet. Dropped with the query cache.
        int64_t cachedView(int64_t queriedClass, int64_t openDeclaring) const;
        void cacheView(int64_t queriedClass, int64_t openDeclaring, int64_t view);

        void dropQueryCache();

    private:
        struct ViewKey
        {
            int64_t queriedClass;
            int64_t openDeclaring;

            bool operator==(const ViewKey& other) const
            {
                return queriedClass == other.queriedClass && openDeclaring == other.openDeclaring;
            }
        };

        struct ViewKeyHash
        {
            size_t operator()(const ViewKey& key) const;
        };

        struct Query
        {
            int64_t queriedClass;
            size_t paramCount;
            bool declaredOnly;
            std::string name;

            bool operator==(const Query& other) const
            {
                return queriedClass == other.queriedClass && paramCount == other.paramCount &&
                       declaredOnly == other.declaredOnly && name == other.name;
            }
        };

        struct QueryHash
        {
            size_t operator()(const Query& query) const;
        };

        std::unordered_map<int64_t, FieldMirror> fields;
        std::unordered_map<int64_t, MethodMirror> methods;
        std::unordered_map<int64_t, ConstructorMirror> constructors;
        std::unordered_map<MemberKey, int64_t, MemberKeyHash> idsByKey;

        // One map per kind; a field query has paramCount 0, a constructor
        // query by arity an empty name.
        std::unordered_map<Query, int64_t, QueryHash> fieldQueries;
        std::unordered_map<Query, int64_t, QueryHash> methodQueries;
        std::unordered_map<Query, int64_t, QueryHash> constructorQueries;
        std::unordered_map<ViewKey, int64_t, ViewKeyHash> views;

        static int64_t lookup(const std::unordered_map<Query, int64_t, QueryHash>& cache, const Query& query);
    };
}
