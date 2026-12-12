#pragma once

#include <unordered_map>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include <cstdint>
#include "ReflectionHandleInfo.hpp"
#include "ReflectionId.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../types/UnifiedType.hpp"

namespace environment
{
    class Environment;
    struct NativeContext;
}

namespace reflection
{
    /**
     * @brief MYT-540: the reflection state of one Environment
     *
     * Maps opaque int64 ids (handles, see ReflectionId) to the runtime
     * definitions behind Class, Field, Method, Constructor and Annotation
     * mirrors. One context per Environment, installed in the Environment's
     * service slot by ReflectionNatives::registerAll and handed to every
     * reflection native as its userData. It replaces the process-wide
     * ReflectionHandleRegistry singleton.
     *
     * Lifecycle: Environment::resetForRebuild resets the context (every entry
     * dropped, a new epoch), and a class removed through
     * Environment::removeClass (library unload) takes its entries with it. An
     * id that no longer resolves (an earlier epoch, an unloaded class, another
     * interpreter's context) fails with a defined "Stale reflection handle" /
     * "belongs to another interpreter" error and never resolves to another
     * definition.
     *
     * Not thread-safe: reflection natives run on the VM thread.
     */
    class ReflectionContext
    {
    private:
        uint32_t epoch;
        uint32_t nextSerial = 1;
        // This context's earlier epochs, to tell a stale id from a foreign one.
        std::vector<uint32_t> pastEpochs;

        // Handle -> ClassDefinition mapping (open and closed class handles)
        std::unordered_map<int64_t, std::shared_ptr<runtimeTypes::klass::ClassDefinition>> classHandles;

        // Reverse mapping: class definition -> its open-form handle. MYT-629:
        // keyed by the definition, not its name.
        std::unordered_map<const runtimeTypes::klass::ClassDefinition*, int64_t> classToHandle;

        std::unordered_map<int64_t, FieldHandleInfo> fieldHandles;
        std::unordered_map<int64_t, MethodHandleInfo> methodHandles;
        std::unordered_map<int64_t, ConstructorHandleInfo> constructorHandles;
        std::unordered_map<int64_t, AnnotationHandleInfo> annotationHandles;

        // ========== Reverse Mapping Caches for Deduplication ==========
        // "classHandle:fieldName" -> handle
        std::unordered_map<std::string, int64_t> fieldKeyToHandle;
        // "classHandle:methodName#count:len:type..." -> handle
        std::unordered_map<std::string, int64_t> methodKeyToHandle;

        // Hot lookup caches for Class.getField/getMethod style reflection.
        // Key includes declared/public mode so access filtering semantics stay exact.
        std::unordered_map<FieldLookupKey, int64_t, FieldLookupKeyHash> fieldLookupKeyToHandle;
        std::unordered_map<MethodLookupKey, int64_t, MethodLookupKeyHash> methodLookupKeyToHandle;
        std::unordered_map<ConstructorLookupKey, int64_t, ConstructorLookupKeyHash> constructorLookupKeyToHandle;

        // "classHandle:ctor:index" -> handle
        std::unordered_map<std::string, int64_t> constructorKeyToHandle;

        // annotation pointer address -> handle
        std::unordered_map<std::uintptr_t, int64_t> annotationPtrToHandle;

        // Every live handle -> its kind (O(1) release, stale-id detection)
        std::unordered_map<int64_t, HandleType> handleTypeMap;

        // ========== Closed-Form (Parameterized) Class Handles ==========
        // Populated ONLY for closed handles (Box<Int>); the handle still lives
        // in classHandles (pointing at the base ClassDefinition) so every
        // class native works on it unchanged.
        std::unordered_map<int64_t, ::types::UnifiedTypePtr> closedHandleReified;

        // Reverse dedup map: closedHandleKey(...) for closed handles, the
        // canonical string for array handles ("Num[]" never collides).
        std::unordered_map<std::string, int64_t> canonicalStringToHandle;

        // MYT-600: array Class handles -> interned array type. Not in
        // classHandles (no ClassDefinition) nor closedHandleReified.
        std::unordered_map<int64_t, ::types::UnifiedTypePtr> arrayHandleTypes;

        // ========== Private Helper Methods ==========
        int64_t nextId();
        // Throws the defined stale / foreign error when `id` was issued but no
        // longer resolves here; returns for an id that is live or never
        // issued (a probe of the wrong table, garbage).
        void throwIfStale(int64_t id) const;
        void dropAll();
        void collectHandlesOf(const runtimeTypes::klass::ClassDefinition& classDef,
                              std::vector<int64_t>& classes, std::vector<int64_t>& others) const;
        void releaseClassHandle(int64_t handle);
        void releaseFieldHandle(int64_t handle);
        void releaseMethodHandle(int64_t handle);
        void releaseConstructorHandle(int64_t handle);
        void releaseAnnotationHandle(int64_t handle);

        static std::string makeFieldKey(int64_t classHandle, const std::string& fieldName);
        static std::string makeMethodKey(int64_t classHandle, const std::string& methodName,
                                         const std::vector<std::string>& paramTypes);
        static std::string makeConstructorKey(int64_t classHandle, int constructorIndex);
        // MYT-629: canonicalStringToHandle's key of a closed class handle.
        static std::string closedHandleKey(const runtimeTypes::klass::ClassDefinition* baseDef,
                                           const std::string& canonical);

    public:
        // Takes a fresh epoch from the process-wide epoch source.
        ReflectionContext();

        ReflectionContext(const ReflectionContext&) = delete;
        ReflectionContext& operator=(const ReflectionContext&) = delete;
        ReflectionContext(ReflectionContext&&) = delete;
        ReflectionContext& operator=(ReflectionContext&&) = delete;

        // ========== Ownership (ReflectionContext_Lifecycle.cpp) ==========

        /**
         * @brief The context of `env`, created and installed in its service
         * slot (with the reset and class-removed hooks) on first use
         */
        static ReflectionContext& install(environment::Environment& env);

        /// The context installed in `env`, or nullptr.
        static ReflectionContext* find(const environment::Environment& env);

        /// The context installed in `env`; throws RuntimeException if none.
        static ReflectionContext& of(const environment::Environment& env);

        /// A native's context: its userData, else the slot of ctx.env.
        static ReflectionContext& of(void* userData, const environment::NativeContext& ctx);

        /// Drops every entry and moves to a new epoch (Environment rebuild).
        void reset();

        /// Drops the entries of `classDef` and of its members (library unload).
        void onClassRemoved(const runtimeTypes::klass::ClassDefinition& classDef);

        uint32_t currentEpoch() const { return epoch; }
        size_t liveHandleCount() const { return handleTypeMap.size(); }

        // ========== Class Handle Management ==========

        int64_t registerClass(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef);

        /// ClassDefinition of an open or closed class handle, or nullptr.
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> getClass(int64_t handle) const;

        /// The open-form handle of `classDef`, or -1.
        int64_t findClassHandle(const runtimeTypes::klass::ClassDefinition* classDef) const;

        int64_t getOrCreateClassHandle(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef);

        /**
         * @brief Handle of a closed parameterized class type (Box<Int>),
         * distinct from the open-form handle of the same base class. It
         * resolves to the base ClassDefinition through getClass().
         */
        int64_t getOrCreateClosedClassHandle(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& baseDef,
            const ::types::UnifiedTypePtr& reified);

        /// The reified type of a closed class handle; nullptr otherwise.
        ::types::UnifiedTypePtr getReifiedType(int64_t handle) const;
        bool isClosedHandle(int64_t handle) const;

        /**
         * @brief MYT-600: Class handle of an array type ("Num[]"). Array
         * handles have no ClassDefinition: getClass() returns nullptr for them.
         */
        int64_t getOrCreateArrayClassHandle(const ::types::UnifiedTypePtr& arrayType);

        /// MYT-600: the array type behind an array Class handle, or nullptr.
        ::types::UnifiedTypePtr getArrayType(int64_t handle) const;

        // ========== Field Handle Management ==========

        int64_t registerField(const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& field,
                              int64_t classHandle, const std::string& fieldName);
        FieldHandleInfo getField(int64_t handle) const;
        const FieldHandleInfo* getFieldInfo(int64_t handle) const;

        int64_t findCachedFieldLookup(int64_t classHandle, const std::string& fieldName,
                                      bool declaredOnly) const;
        void cacheFieldLookup(int64_t classHandle, const std::string& fieldName,
                              bool declaredOnly, int64_t fieldHandle);

        // ========== Method Handle Management ==========

        int64_t registerMethod(const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method,
                               int64_t classHandle, const std::string& methodName);
        MethodHandleInfo getMethod(int64_t handle) const;
        const MethodHandleInfo* getMethodInfo(int64_t handle) const;

        int64_t findCachedMethodLookup(int64_t classHandle, const std::string& methodName,
                                       size_t paramCount, bool declaredOnly) const;
        void cacheMethodLookup(int64_t classHandle, const std::string& methodName,
                               size_t paramCount, bool declaredOnly, int64_t methodHandle);

        int64_t findCachedConstructorLookup(int64_t classHandle, size_t paramCount,
                                            bool declaredOnly) const;
        void cacheConstructorLookup(int64_t classHandle, size_t paramCount,
                                    bool declaredOnly, int64_t constructorHandle);

        // ========== Constructor Handle Management ==========

        int64_t registerConstructor(const std::shared_ptr<runtimeTypes::klass::ConstructorDefinition>& constructor,
                                    int64_t classHandle, int constructorIndex);
        ConstructorHandleInfo getConstructor(int64_t handle) const;
        const ConstructorHandleInfo* getConstructorInfo(int64_t handle) const;

        // ========== Annotation Handle Management ==========

        /**
         * @param ownerClassHandle the class handle whose declaration or member
         *        carries the annotation (0 for an annotation definition's
         *        meta-annotation); unloading that class drops the handle
         */
        int64_t registerAnnotation(const std::shared_ptr<ast::nodes::annotations::AnnotationNode>& annotation,
                                   const std::string& annotationName, int64_t ownerClassHandle);
        AnnotationHandleInfo getAnnotation(int64_t handle) const;

        // ========== Utility Methods ==========

        /// Releases one handle (and its dedup and cache entries).
        void releaseHandle(int64_t handle);

        /// Class, field, method, constructor and annotation handles.
        size_t getTotalHandleCount() const;
    };

} // namespace reflection
