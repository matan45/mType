#pragma once

#include <unordered_map>
#include <unordered_set>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>
#include <cstdint>
#include "MemberLookup.hpp"
#include "MirrorFactory.hpp"
#include "MirrorRegistry.hpp"
#include "ReflectionHandleInfo.hpp"
#include "ReflectionId.hpp"
#include "TypeMirrorFactory.hpp"
#include "TypeMirrorRecord.hpp"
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
     * id that no longer resolves never resolves to another definition: that of
     * an earlier epoch or an unloaded class is an IllegalStateException
     * "Stale reflection handle: ..." a script can catch (MYT-757), one of
     * another interpreter's context a plain "belongs to another interpreter"
     * error (the host mixed two interpreters up).
     *
     * Not thread-safe: reflection natives run on the VM thread.
     */
    class ReflectionContext
    {
    private:
        // The Environment that holds this context (so it outlives it), whose
        // IllegalStateException a stale id raises.
        const environment::Environment& owner;
        uint32_t epoch;
        uint32_t nextSerial = 1;
        // This context's earlier epochs, to tell a stale id from a foreign one.
        std::vector<uint32_t> pastEpochs;

        // Handle -> ClassDefinition mapping (open and closed class handles)
        std::unordered_map<int64_t, std::shared_ptr<runtimeTypes::klass::ClassDefinition>> classHandles;

        // Reverse mapping: class definition -> its open-form handle. MYT-629:
        // keyed by the definition, not its name.
        std::unordered_map<const runtimeTypes::klass::ClassDefinition*, int64_t> classToHandle;

        // MYT-542: field, method and constructor mirrors, keyed by
        // (declaring class, definition), and the lookup cache.
        MirrorRegistry members;

        std::unordered_map<int64_t, AnnotationHandleInfo> annotationHandles;

        // annotation pointer address -> handle
        std::unordered_map<std::uintptr_t, int64_t> annotationPtrToHandle;

        // Every live handle -> its kind (O(1) release, stale-id detection)
        std::unordered_map<int64_t, HandleType> handleTypeMap;

        // ========== Closed-Form (Parameterized) Class Handles ==========
        // Populated ONLY for closed handles (Box<Int>); the handle still lives
        // in classHandles (pointing at the base ClassDefinition) so every
        // class native works on it unchanged.
        std::unordered_map<int64_t, ::types::UnifiedTypePtr> closedHandleReified;

        // Reverse dedup map: closedHandleKey(...) for closed class and closed
        // interface handles, the canonical string for array and primitive
        // handles ("Num[]", "int"; never colliding with a closed key's '@').
        std::unordered_map<std::string, int64_t> canonicalStringToHandle;

        // MYT-544 (arrays MYT-600): Class handles with no ClassDefinition —
        // arrays, interfaces, primitives, type parameters. Not in classHandles,
        // so getClass() is null for them; TypeMirrorRecord says what they are.
        std::unordered_map<int64_t, TypeMirrorRecord> typeMirrors;
        // Open interface handles by definition (as classToHandle for classes).
        std::unordered_map<const void*, int64_t> interfaceToHandle;
        // Type-parameter handles by (declaring definition, index).
        std::map<std::pair<const void*, size_t>, int64_t> typeParameterHandles;

        // ========== Canonical Script Mirrors (MYT-543) ==========
        // The canonical Class object of each class handle (open, closed,
        // array); members and annotations keep theirs in their record.
        std::unordered_map<int64_t, value::Value> classMirrors;
        MirrorFactory mirrorFactory;

        // MYT-556 (ReflectionContext_Libraries.cpp): the canonical Library
        // object of each library name, built on first use; dropped with its
        // library (unload, rebuild).
        std::unordered_map<std::string, value::Value> libraryMirrors;

        // ========== Private Helper Methods ==========
        int64_t nextId();
        // Throws the defined stale / foreign error when `id` was issued but no
        // longer resolves here; returns for an id that is live or never
        // issued (a probe of the wrong table, garbage).
        void throwIfStale(int64_t id) const;
        void dropAll();
        // Class handles whose type mentions `name` (closed generics, arrays).
        void collectNaming(const std::string& name, std::unordered_set<int64_t>& owned) const;
        // Releases `owned` with every handle that depends on one of them: type
        // parameters they declare, members they declare, annotations they own.
        void releaseOwned(std::unordered_set<int64_t> owned);
        void releaseClassHandle(int64_t handle);
        // MYT-544: drops a type mirror's record and its dedup key.
        void releaseTypeMirror(int64_t handle);
        void releaseAnnotationHandle(int64_t handle);
        int64_t addTypeMirror(TypeMirrorRecord record);

        // MYT-542 (ReflectionContext_Members.cpp): the class a member query
        // runs on; nullptr for an array mirror (which has no members);
        // throws "Invalid class handle" for anything else.
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classForLookup(int64_t classHandle) const;
        // The id of the mirror of a hit reached through `queriedClass`,
        // created on first use (MYT-558: one per declaring view).
        int64_t internField(const std::shared_ptr<environment::Environment>& env, const FieldHit& hit,
                            int64_t queriedClass);
        int64_t internMethod(const std::shared_ptr<environment::Environment>& env, const MethodHit& hit,
                             int64_t queriedClass);
        // `view`: the declaring view (memberView); `open`: the open handle
        // of the class or interface that declares `method`.
        int64_t internMethodOf(int64_t view, int64_t open,
                               const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method,
                               const std::string& name);
        // MYT-551: `viewClass` is the (open or closed) class handle the
        // constructor was looked up through, the class it instantiates and
        // (MYT-558) its declaring view; one mirror per (it, definition).
        int64_t internConstructor(const ConstructorHit& hit, int64_t viewClass);

        // ========== MYT-550 / MYT-551: lookups (ReflectionContext_Signatures.cpp) ==========
        struct MethodCandidate
        {
            int64_t declaring;  // MYT-558: its declaring view through the queried class
            int64_t open;       // the open class or interface handle that declares it
            std::shared_ptr<runtimeTypes::klass::MethodDefinition> method;
        };
        // The methods named `name` (with `arity` parameters, when given) a
        // lookup on `classHandle` sees: one per signature, a nearer one
        // hiding a farther one (MemberLookup::methodsNamed); an interface's
        // own and inherited methods.
        std::vector<MethodCandidate> methodCandidates(const std::shared_ptr<environment::Environment>& env,
                                                      int64_t classHandle, const std::string& name,
                                                      std::optional<size_t> arity, bool declaredOnly);
        // The one candidate a lookup answers (public scope: public ones only).
        // None: NoSuchMethodException ("not public" when only non-public
        // ones match); more than one: IllegalArgumentException (D5).
        int64_t selectMethod(const std::shared_ptr<environment::Environment>& env,
                             std::vector<MethodCandidate> candidates, const std::string& name,
                             const std::string& what, bool declaredOnly);
        int64_t selectConstructor(const std::shared_ptr<environment::Environment>& env, int64_t classHandle,
                                  std::vector<ConstructorHit> candidates, const std::string& what, bool declaredOnly);
        // Whether `types` are a member's parameter types: the declared ones
        // (exact), or else each one's erasure or, for a closed class, its
        // substituted type argument (loose).
        bool parametersMatch(const std::shared_ptr<environment::Environment>& env, const TypeScope& scope,
                             const std::vector<::types::UnifiedTypePtr>& declared, std::span<const int64_t> types,
                             bool exact, int64_t viewHandle);

        // MYT-558 (ReflectionContext_Views.cpp): the declaring view of a
        // member of `openDeclaring` (an open class or interface handle)
        // reached through `queriedClass`: the open handle for a static
        // member, a non-generic declarer or an open queried type; the queried
        // handle when it is a view of the declarer itself; else the queried
        // type projected onto the declarer (Sub extends Base<String> -> the
        // closed Base<String>), the open handle when that fails (a raw step).
        int64_t memberView(const std::shared_ptr<environment::Environment>& env, int64_t queriedClass,
                           int64_t openDeclaring, bool isStatic);
        int64_t projectedView(const std::shared_ptr<environment::Environment>& env, int64_t queriedClass,
                              int64_t openDeclaring);

        // MYT-544 (ReflectionContext_Interfaces.cpp): the open interface
        // handle behind an interface handle (open or closed), or 0.
        int64_t openInterfaceHandle(int64_t classHandle) const;
        // The abstract methods of an open interface handle's interface,
        // built on first use.
        const std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>& interfaceMethodsOf(
            int64_t openHandle);
        // (declaring open interface handle, method) of every method the
        // interface lists: its own, then (unless declaredOnly) the inherited
        // ones, nearer (name, arity) hiding farther.
        std::vector<std::pair<int64_t, std::shared_ptr<runtimeTypes::klass::MethodDefinition>>>
        interfaceMethodHits(const std::shared_ptr<environment::Environment>& env, int64_t openHandle,
                            bool declaredOnly);

        // MYT-543 (ReflectionContext_Mirrors.cpp): the canonical-object slot
        // of a live handle of `kind`, or nullptr.
        value::Value* mirrorSlot(int64_t handle, HandleType kind);
        // A new canonical object for the live `handle` of `kind`.
        value::Value createMirror(const std::shared_ptr<environment::Environment>& env, int64_t handle,
                                  HandleType kind);
        // Drops every canonical object (an unloaded reflect-library class).
        void dropMirrors();
        [[noreturn]] static void raiseForged(const std::shared_ptr<environment::Environment>& env,
                                             const std::string& kindName);
        // MYT-629: canonicalStringToHandle's key of a closed class handle
        // (MYT-544: and of a closed interface handle, keyed by its interface).
        static std::string closedHandleKey(const void* baseDef, const std::string& canonical);

    public:
        // Takes a fresh epoch from the process-wide epoch source. For
        // install(): a context belongs to one Environment.
        explicit ReflectionContext(const environment::Environment& owner);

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

        /// MYT-544: drops the mirrors of `iface` (a removed interface) and of
        /// everything that depends on it.
        void onInterfaceRemoved(const runtimeTypes::klass::InterfaceDefinition& iface);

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

        /// MYT-551: a closed class handle's type arguments by its class's
        /// type-parameter names (Box<Int>: T -> Int); empty for an open one.
        std::unordered_map<std::string, ::types::UnifiedTypePtr> typeSubstitutionOf(int64_t classHandle) const;

        /// MYT-551: the same, spelled as an ObjectInstance carries its
        /// bindings (T -> "Int", "Map<String, Int>"; UnifiedType::toString).
        std::unordered_map<std::string, std::string> typeBindingsOf(int64_t classHandle) const;

        /// MYT-558 (ReflectionContext_Views.cpp): the type arguments of a
        /// member's declaring view by its declarer's type-parameter names, for
        /// a closed class (as typeSubstitutionOf) or a closed interface
        /// (List<Int>: E -> Int); empty for an open view.
        std::unordered_map<std::string, ::types::UnifiedTypePtr> typeArgumentsOf(int64_t viewHandle);

        /// MYT-558: the id of the method's mirror under its open declaring
        /// class, the declarer of its own type parameters (so a view that
        /// goes away cannot strand them).
        int64_t canonicalMethodId(const MethodMirror& method);

        /**
         * @brief MYT-600: Class handle of an array type ("Num[]"). Array
         * handles have no ClassDefinition: getClass() returns nullptr for them.
         */
        int64_t getOrCreateArrayClassHandle(const ::types::UnifiedTypePtr& arrayType);

        /// MYT-600: the array type behind an array Class handle, or nullptr.
        ::types::UnifiedTypePtr getArrayType(int64_t handle) const;

        // ========== MYT-544: Class handles of every kind (ReflectionContext_Types.cpp) ==========

        /**
         * @brief The record of a Class handle that is not a class (array,
         * interface, primitive, type parameter); nullptr for a class handle
         * or an id that is not live (a stale id throws the stale error).
         */
        const TypeMirrorRecord* typeMirror(int64_t handle) const;

        /// The open handle of an interface, keyed by its definition.
        int64_t getOrCreateInterfaceHandle(const std::shared_ptr<runtimeTypes::klass::InterfaceDefinition>& iface);

        /// A closed interface type ("Comparable<Int>"), distinct from the open one.
        int64_t getOrCreateClosedInterfaceHandle(const std::shared_ptr<runtimeTypes::klass::InterfaceDefinition>& iface,
                                                 const ::types::UnifiedTypePtr& reified);

        /// A primitive type: int, float, bool, string, void or lambda.
        int64_t getOrCreatePrimitiveHandle(const ::types::UnifiedTypePtr& primitive, const std::string& name);

        /// MYT-653: the built-in Promise, open ("Promise") or closed
        /// ("Promise<Done>"), keyed by its canonical string.
        int64_t getOrCreatePromiseHandle(const ::types::UnifiedTypePtr& promiseType);

        /// A type parameter, keyed by (declarer, index).
        int64_t getOrCreateTypeParameterHandle(const TypeParameterSpec& spec);

        /**
         * @brief The interface behind an interface handle (open or closed),
         * or nullptr for any other handle. An interface the registry has
         * dropped since gives the stale-handle error (its handles go too).
         */
        std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> getInterface(int64_t handle);

        // ========== Member Mirrors (MYT-542, ReflectionContext_Members.cpp) ==========
        //
        // Lookups on the class behind `classHandle` (open, closed or array).
        // A member reached through any class is one mirror per (declaring
        // view, definition), MYT-558: Box<Int> and Box have their own, Sub
        // and Base<String> share Base's; see MemberLookup for the scope
        // rules. Failures raise the MYT-541 typed exceptions through `env`.

        int64_t fieldMirror(const std::shared_ptr<environment::Environment>& env, int64_t classHandle,
                            const std::string& name, bool declaredOnly);
        std::vector<int64_t> fieldMirrors(const std::shared_ptr<environment::Environment>& env, int64_t classHandle,
                                          bool declaredOnly);

        /// MYT-658: the field a store by name on an object of `classHandle`
        /// reaches (the nearest declaration, whatever its access), or nullptr.
        const FieldMirror* fieldForStore(const std::shared_ptr<environment::Environment>& env, int64_t classHandle,
                                         const std::string& name);

        int64_t methodMirror(const std::shared_ptr<environment::Environment>& env, int64_t classHandle,
                             const std::string& name, size_t paramCount, bool declaredOnly);
        // MYT-544: `env` finds an interface's super-interfaces.
        std::vector<int64_t> methodMirrors(const std::shared_ptr<environment::Environment>& env, int64_t classHandle,
                                           bool declaredOnly);

        int64_t constructorMirror(const std::shared_ptr<environment::Environment>& env, int64_t classHandle,
                                  size_t paramCount, bool declaredOnly);
        std::vector<int64_t> constructorMirrors(int64_t classHandle, bool declaredOnly);

        // MYT-550 / MYT-551: lookups by parameter types (Class handles of any
        // kind, in order). A member matches when its declared parameter types
        // are exactly these; failing that, when each is the declared type's
        // erasure (Object for `T`, Box for `Box<Int>`) or, on a closed class,
        // its type argument (Int for `T` on Box<Int>).
        int64_t methodMirrorBySignature(const std::shared_ptr<environment::Environment>& env, int64_t classHandle,
                                        const std::string& name, std::span<const int64_t> parameterTypes,
                                        bool declaredOnly);
        int64_t constructorMirrorBySignature(const std::shared_ptr<environment::Environment>& env,
                                             int64_t classHandle, std::span<const int64_t> parameterTypes,
                                             bool declaredOnly);

        // ========== MYT-556: libraries (ReflectionContext_Libraries.cpp) ==========

        /// The canonical Library object of `name` (ProgramCatalog::MAIN or a
        /// loaded library); lib/reflect's Library class must be loaded.
        value::Value libraryMirror(const std::shared_ptr<environment::Environment>& env, const std::string& name);

        /// The library name of a Library object this context handed out.
        /// IllegalStateException when that library was unloaded since (a
        /// reload makes a new Library), IllegalArgumentException for any other
        /// value.
        std::string resolveLibrary(const std::shared_ptr<environment::Environment>& env, const value::Value& object);

        // ========== Canonical Script Mirrors (MYT-543, ReflectionContext_Mirrors.cpp) ==========
        //
        // One script object per reflection id: the reflect library's Class,
        // Field, Method, Constructor or Annotation, built natively on first
        // use (MirrorFactory) and returned for every later request, so `==`
        // on mirrors is identity. A mirror lives as long as its id: a rebuild
        // (reset) and an unload drop it.

        /// The canonical object of `handle` (a class, member or annotation id).
        value::Value mirrorOf(const std::shared_ptr<environment::Environment>& env, int64_t handle);

        /// mirrorOf for an int id; 0 (a lookup miss) gives null.
        value::Value mirrorOrNull(const std::shared_ptr<environment::Environment>& env, const value::Value& id);

        /// An array of the mirrors of an int[] of ids of `kind`.
        value::Value mirrorArray(const std::shared_ptr<environment::Environment>& env, const value::Value& ids,
                                 HandleType kind);

        struct MirrorRef
        {
            int64_t handle;
            bool accessible;  // the member's setAccessible flag (false for a class)
        };

        /**
         * @brief The id behind a mirror object, accepting only the canonical
         * object of that id
         *
         * Raises IllegalArgumentException for a value that is not a `kind`
         * mirror and for a forged one (an object built some other way, e.g.
         * through a private constructor made accessible); throws the stale
         * error for a mirror whose id no longer resolves (kept across a
         * rebuild, its class unloaded).
         */
        MirrorRef resolveMirror(const std::shared_ptr<environment::Environment>& env, const value::Value& object,
                                HandleType kind);

        /// The canonical name of a class handle: "Box<Int>" (closed), "Num[]" (array), "Box" (open).
        std::string canonicalClassName(int64_t classHandle) const;

        // ========== Member Records ==========

        FieldHandleInfo getField(int64_t handle) const;
        const FieldHandleInfo* getFieldInfo(int64_t handle) const;

        MethodHandleInfo getMethod(int64_t handle) const;
        const MethodHandleInfo* getMethodInfo(int64_t handle) const;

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
        /// MYT-554: where the annotation's toObject() instance is kept (void
        /// until built); null for an unknown handle.
        value::Value* annotationObjectSlot(int64_t handle);

        // ========== Utility Methods ==========

        /// Releases one handle (and its dedup and cache entries).
        void releaseHandle(int64_t handle);

        /// Class, field, method, constructor and annotation handles.
        size_t getTotalHandleCount() const;
    };

} // namespace reflection
