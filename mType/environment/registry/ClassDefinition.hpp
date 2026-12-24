#pragma once
#include <unordered_map>
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include <utility>
#include "ConstructorDefinition.hpp"
#include "DefinitionOrigin.hpp"
#include "FieldDefinition.hpp"
#include "MethodDefinition.hpp"
#include "../../ast/GenericTypeParameter.hpp"
#include "../../ast/VisibilityModifier.hpp"
#include "../../ast/nodes/annotations/AnnotationNode.hpp"
#include "../../types/UnifiedType.hpp"

namespace vm
{
    class MethodSignature; // Forward declaration
}

namespace runtimeTypes::klass
{
    class InterfaceRegistry; // Forward declaration
    class ClassDefinition;
}

namespace value::poolhooks
{
    // MYT-629: ObjectInstancePool's purge of a dead class's bucket
    // (ObjectInstancePool.cpp; a no-op in the language server's stubs).
    void onClassDestroyed(const runtimeTypes::klass::ClassDefinition* classDef) noexcept;
}

namespace runtimeTypes::klass
{
    class ClassDefinition
    {
    private:
        std::string name;
        // Instance members
        std::unordered_map<std::string, std::shared_ptr<FieldDefinition>> instanceFields;
        std::vector<std::string> instanceFieldOrder;
        // NEW: Support multiple overloads per method name
        std::unordered_map<std::string, std::vector<std::shared_ptr<MethodDefinition>>> instanceMethods;
        std::vector<std::string> instanceMethodOrder;
        // MYT-274: compiler-synthesized instance methods (auto hashCode/
        // equals from StructuralEqualitySynthesisPass). Stored separately
        // from `instanceMethods` so that adding them does NOT perturb the
        // user-method unordered_map's bucket layout — preserving the
        // iteration order observable via reflection's getDeclaredMethods.
        // Method resolution (findInstanceMethod) consults both containers;
        // user-declared methods take precedence over synthetic on lookup
        // collisions.
        std::unordered_map<std::string, std::vector<std::shared_ptr<MethodDefinition>>> syntheticInstanceMethods;

        // Static members
        std::unordered_map<std::string, std::shared_ptr<FieldDefinition>> staticFields;
        std::vector<std::string> staticFieldOrder;
        // NEW: Support multiple overloads per method name
        std::unordered_map<std::string, std::vector<std::shared_ptr<MethodDefinition>>> staticMethods;
        std::vector<std::string> staticMethodOrder;

        // Constructors and destructor
        std::vector<std::shared_ptr<ConstructorDefinition>> constructors;

        // NEW: Generic support
        std::vector<ast::GenericTypeParameter> genericParameters;
        bool isGenericClass;

        // NEW: Interface support
        std::vector<std::string> implementedInterfaces;

        // NEW: Inheritance support
        std::string parentClassName;
        std::weak_ptr<ClassDefinition> parentClass;

        // NEW: Generic type substitution for parent class
        // Maps parent's generic type parameters to concrete types
        // E.g., when StringProcessor extends Processor<String>, maps: T → String
        std::unordered_map<std::string, std::string> parentTypeSubstitutionMap;

        // NEW (Phase 4): Full inheritance substitution chain for multi-level inheritance
        // For GrandChild<Int> extends Child<String> extends Parent<T>:
        // Stores: [{T: String}, {U: Int}] - ordered from root to current
        std::vector<::types::TypeSubstitutionMap> inheritanceSubstitutionChain;

        // NEW (Phase 4): Reified type for this class instantiation
        // E.g., Container<String> as a distinct type from Container<Int>
        ::types::UnifiedTypePtr reifiedType;

        // NEW: Final modifier to prevent inheritance
        bool finalClass;

        // NEW: Abstract modifier for abstract classes
        bool abstractClass;

        // NEW: Value class modifier for value types (copy semantics, lightweight)
        bool valueClass;
        std::unordered_set<std::string> abstractMethods; // Track which methods are abstract

        // NEW: Annotations for this class
        std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> annotations;

        // MYT-545: the top-level visibility (`private class X` is file-local).
        ast::VisibilityModifier visibility = ast::VisibilityModifier::PUBLIC;

    public:
        const std::string& getName() const { return name; }

        ast::VisibilityModifier getVisibility() const { return visibility; }
        void setVisibility(ast::VisibilityModifier modifier) { visibility = modifier; }

        explicit ClassDefinition(const std::string& n)
            : name(n), isGenericClass(false), finalClass(false), abstractClass(false), valueClass(false)
        {
        }

        // NEW: Constructor with generic parameters
        explicit ClassDefinition(const std::string& n, const std::vector<ast::GenericTypeParameter>& generics)
            : name(n), genericParameters(generics), isGenericClass(!generics.empty()), finalClass(false),
              abstractClass(false), valueClass(false)
        {
        }

        // MYT-629: takes the class's bucket of pooled instances with it
        // (value::ObjectInstancePool::onClassDestroyed). Inline, as the
        // implicit destructor was: an out-of-line one measured ~6% slower on
        // collection_foreach_lambda_hot (JIT) although it never ran in the
        // loop, from the code generated around it.
        ~ClassDefinition() { value::poolhooks::onClassDestroyed(this); }

        // Query methods
        bool hasField(const std::string& fieldName) const;
        bool hasMethod(const std::string& methodName) const;
        bool hasStaticField(const std::string& fieldName) const;
        bool hasStaticMethod(const std::string& methodName) const;
        ConstructorDefinition* findConstructor(size_t argCount) const;
        // For a caller without a compile-time choice (the host API, old
        // bytecode): the constructor of this arity that fits the values best
        // (MYT-721: exact types and classes first, then a conversion; the
        // first declared on a tie, or when none fits).
        ConstructorDefinition* findConstructorByTypes(std::span<const value::Value> args) const;
        // MYT-721: the constructor the compiler chose, named by its
        // getTypeSignature(); nullptr when the class has none like it.
        ConstructorDefinition* findConstructorBySignature(const std::string& signature, size_t argCount) const;
        // The one an instruction means: by `signature`, or by the values when null.
        ConstructorDefinition* selectConstructor(std::span<const value::Value> args, const std::string* signature) const;
        size_t countConstructors(size_t argCount) const;

        // Getter methods for AST node integration
        const std::string& getClassName() const;
        const std::unordered_map<std::string, std::shared_ptr<FieldDefinition>>& getInstanceFields() const;

        // PERFORMANCE: Get total field count including inherited fields (cached)
        size_t getTotalFieldCount() const;

        // NEW: Returns map of method name -> vector of overloads
        const std::unordered_map<std::string, std::vector<std::shared_ptr<MethodDefinition>>>&
        getInstanceMethods() const;
        const std::unordered_map<std::string, std::shared_ptr<FieldDefinition>>& getStaticFields() const;
        // NEW: Returns map of method name -> vector of overloads
        const std::unordered_map<std::string, std::vector<std::shared_ptr<MethodDefinition>>>& getStaticMethods() const;
        const std::vector<std::string>& getInstanceFieldOrder() const;
        const std::vector<std::string>& getStaticFieldOrder() const;
        const std::vector<std::string>& getInstanceMethodOrder() const;
        const std::vector<std::string>& getStaticMethodOrder() const;
        const std::vector<std::shared_ptr<ConstructorDefinition>>& getConstructors() const;

        // Setter/adder methods for AST node integration
        void addInstanceField(const std::string& name, std::shared_ptr<FieldDefinition> field);
        void addInstanceMethod(const std::string& name, std::shared_ptr<MethodDefinition> method);
        void addStaticField(const std::string& name, std::shared_ptr<FieldDefinition> field);
        void addStaticMethod(const std::string& name, std::shared_ptr<MethodDefinition> method);
        void addConstructor(std::shared_ptr<ConstructorDefinition> constructor);

        // Utility methods
        size_t getInstanceFieldCount() const;
        size_t getInstanceMethodCount() const;
        size_t getStaticFieldCount() const;
        size_t getStaticMethodCount() const;
        size_t getConstructorCount() const;

        // Additional compatibility methods
        void addField(std::shared_ptr<FieldDefinition> field);
        void addMethod(std::shared_ptr<MethodDefinition> method);
        std::shared_ptr<FieldDefinition> getField(const std::string& fieldName) const;
        std::shared_ptr<MethodDefinition> getMethod(const std::string& methodName) const;
        std::shared_ptr<ConstructorDefinition> getConstructor() const;
        std::shared_ptr<MethodDefinition> findMethod(const std::string& methodName, size_t argCount) const;

        // NEW: Separate static and instance method lookup
        std::shared_ptr<MethodDefinition> getStaticMethod(const std::string& methodName) const;
        std::shared_ptr<MethodDefinition> getInstanceMethod(const std::string& methodName) const;
        std::shared_ptr<MethodDefinition> findStaticMethod(const std::string& methodName, size_t argCount) const;
        std::shared_ptr<MethodDefinition> findInstanceMethod(const std::string& methodName, size_t argCount) const;

        // NEW: Overload-specific methods
        // Get all overloads for a method name
        std::vector<std::shared_ptr<MethodDefinition>> getAllInstanceMethodOverloads(
            const std::string& methodName) const;
        std::vector<std::shared_ptr<MethodDefinition>> getAllStaticMethodOverloads(const std::string& methodName) const;
        // MYT-550: the compiler-synthesized overloads of `methodName` (MYT-274), declared here.
        std::vector<std::shared_ptr<MethodDefinition>> getSyntheticInstanceMethodOverloads(
            const std::string& methodName) const;

        // Get all overloads including inherited methods from parent classes
        std::vector<std::shared_ptr<MethodDefinition>> getAllInstanceMethodOverloadsInHierarchy(
            const std::string& methodName) const;
        std::vector<std::shared_ptr<MethodDefinition>> getAllStaticMethodOverloadsInHierarchy(
            const std::string& methodName) const;

        // Find method by signature (with type parameters)
        std::shared_ptr<MethodDefinition> findInstanceMethodBySignature(
            const std::string& methodName,
            const std::vector<std::pair<std::string, value::ParameterType>>& parameters) const;
        std::shared_ptr<MethodDefinition> findStaticMethodBySignature(
            const std::string& methodName,
            const std::vector<std::pair<std::string, value::ParameterType>>& parameters) const;

        // Find method by signature in hierarchy (searches parent classes)
        std::shared_ptr<MethodDefinition> findInstanceMethodBySignatureInHierarchy(
            const std::string& methodName,
            const std::vector<std::pair<std::string, value::ParameterType>>& parameters) const;
        std::shared_ptr<MethodDefinition> findStaticMethodBySignatureInHierarchy(
            const std::string& methodName,
            const std::vector<std::pair<std::string, value::ParameterType>>& parameters) const;

        // Find method by type signature string
        std::shared_ptr<MethodDefinition> findInstanceMethodByTypeSignature(
            const std::string& methodName,
            const std::string& typeSignature) const;
        std::shared_ptr<MethodDefinition> findStaticMethodByTypeSignature(
            const std::string& methodName,
            const std::string& typeSignature) const;

        // NEW: Generic-related methods
        bool isGeneric() const { return isGenericClass; }
        const std::vector<ast::GenericTypeParameter>& getGenericParameters() const { return genericParameters; }

        void setGenericParameters(const std::vector<ast::GenericTypeParameter>& params)
        {
            genericParameters = params;
            isGenericClass = !params.empty();
        }

        size_t getGenericParameterCount() const { return genericParameters.size(); }
        std::string getBaseName() const { return getName(); }

        // Get full generic class name like "Box<T>"
        std::string getGenericClassName() const;

        // Check if a type parameter exists
        bool hasGenericParameter(const std::string& paramName) const;

        // NEW: Interface-related methods
        const std::vector<std::string>& getImplementedInterfaces() const { return implementedInterfaces; }

        void setImplementedInterfaces(const std::vector<std::string>& interfaces)
        {
            implementedInterfaces = interfaces;
        }

        void addImplementedInterface(const std::string& interfaceName)
        {
            implementedInterfaces.push_back(interfaceName);
        }

        // Direct interface checking (does not support transitive interface inheritance)
        bool implementsInterface(const std::string& interfaceName) const;

        // Full interface checking with transitive inheritance support (requires InterfaceRegistry)
        bool implementsInterface(const std::string& interfaceName, std::shared_ptr<InterfaceRegistry> registry) const;

        // NEW: Inheritance-related methods
        bool isSubclassOf(const std::string& className) const;

        // Parent class management
        const std::string& getParentClassName() const { return parentClassName; }
        void setParentClassName(const std::string& parent) { parentClassName = parent; }
        bool hasParentClass() const { return !parentClassName.empty(); }

        std::shared_ptr<ClassDefinition> getParentClass() const { return parentClass.lock(); }

        // MYT-745: the library (after a rebuild, the program) that declared
        // the class is no longer loaded. Its objects may live on; what they can
        // still do: vm::runtime::utils::UnloadedClass.
        bool isUnloaded() const noexcept { return unloaded; }
        // From now on the class owns its parent, as no registry does: call it
        // while that is registered.
        void markUnloaded();

        void setParentClass(std::shared_ptr<ClassDefinition> parent)
        {
            parentClass = parent;
            // Only set parentClassName if it hasn't been explicitly set already
            // This preserves generic type arguments like "BaseContainer<T>"
            if (parent && parentClassName.empty())
            {
                parentClassName = parent->getName();
            }
            // Phase 3b: gaining a parent flips the trivially-skippable answer
            // unconditionally to false. MYT-719: the field layout, the field
            // count and the resolved methods come from the parent chain too.
            invalidateInheritedCaches();
        }

        // MYT-719: drops everything computed from the parent chain, so it is
        // recomputed lazily. Descendants are the caller's (ParentRelinker).
        void invalidateInheritedCaches() const
        {
            fieldIndexMapBuilt = false;
            totalFieldCountCached = false;
            instanceMethodCache.clear();
            initTriviallySkippableCached = false;
        }

        // MYT-719: a class of the chain records a parent that is not linked
        // (its library is not loaded yet): the inherited layout is unknown.
        bool hasUnresolvedAncestor() const;

        // Generic type substitution management
        const std::unordered_map<std::string, std::string>& getParentTypeSubstitutionMap() const
        {
            return parentTypeSubstitutionMap;
        }

        void setParentTypeSubstitutionMap(const std::unordered_map<std::string, std::string>& map)
        {
            parentTypeSubstitutionMap = map;
        }

        void addParentTypeSubstitution(const std::string& genericParam, const std::string& concreteType)
        {
            parentTypeSubstitutionMap[genericParam] = concreteType;
        }

        // NEW (Phase 4): Inheritance substitution chain methods
        const std::vector<::types::TypeSubstitutionMap>& getInheritanceSubstitutionChain() const
        {
            return inheritanceSubstitutionChain;
        }

        void setInheritanceSubstitutionChain(const std::vector<::types::TypeSubstitutionMap>& chain)
        {
            inheritanceSubstitutionChain = chain;
        }

        void addToInheritanceChain(const ::types::TypeSubstitutionMap& substitutions)
        {
            inheritanceSubstitutionChain.push_back(substitutions);
        }

        // NEW (Phase 4): Reified type methods
        ::types::UnifiedTypePtr getReifiedType() const { return reifiedType; }

        void setReifiedType(::types::UnifiedTypePtr type)
        {
            reifiedType = std::move(type);
        }

        // NEW (Phase 4): Resolve a type considering the full inheritance chain
        ::types::UnifiedTypePtr resolveTypeInContext(const ::types::UnifiedTypePtr& type) const;

        // Polymorphic method lookup
        std::shared_ptr<MethodDefinition> findMethodInHierarchy(const std::string& methodName, size_t argCount) const;
        std::shared_ptr<MethodDefinition> findInstanceMethodInHierarchy(const std::string& methodName,
                                                                        size_t argCount) const;
        std::shared_ptr<MethodDefinition> findStaticMethodInHierarchy(const std::string& methodName,
                                                                      size_t argCount) const;

        // NEW: MethodSignature-based lookups (recommended over argCount-based methods)
        // These eliminate confusion about implicit 'this' parameter counting
        std::shared_ptr<MethodDefinition> findInstanceMethod(const vm::MethodSignature& signature) const;
        std::shared_ptr<MethodDefinition> findStaticMethod(const vm::MethodSignature& signature) const;
        std::shared_ptr<MethodDefinition> findInstanceMethodInHierarchy(const vm::MethodSignature& signature) const;
        std::shared_ptr<MethodDefinition> findStaticMethodInHierarchy(const vm::MethodSignature& signature) const;

        // PERFORMANCE: Cached method lookup result containing method, defining class, and qualified name
        struct MethodLookupResult {
            std::shared_ptr<MethodDefinition> method;
            std::string definingClassName;
            std::string qualifiedName;  // PERFORMANCE: Pre-built qualified name for function lookup
        };

        // PERFORMANCE: Cached instance method lookup - O(1) for repeated calls
        // Returns the method, defining class, and pre-built qualified name in a single traversal
        MethodLookupResult findInstanceMethodCached(const std::string& methodName, size_t argCount) const;
        // MYT-549: the same lookup without copying the result (a shared_ptr
        // and two strings): the cached entry itself, whose `method` is null
        // when nothing matches. Entries are never removed, so the reference
        // stays valid as long as the class.
        const MethodLookupResult& findInstanceMethodCachedEntry(const std::string& methodName, size_t argCount) const;

        // Signature-aware cached instance method lookup for compiler-emitted
        // call names. If callName contains a type signature, the exact overload
        // is selected; otherwise this falls back to arg-count lookup.
        MethodLookupResult findInstanceMethodForCallNameCached(
            const std::string& callName,
            size_t argCount) const;

        // MYT-499: for each ancestor, nearest first, its type parameters as
        // this class binds them (`Leaf extends Shelf<Apple>`, `Shelf<E> extends
        // Tray<E>`: {E: Apple}, {T: Apple}).
        std::vector<std::unordered_map<std::string, std::string>> ancestorTypeBindings() const;

        // MYT-732: `typeSignature`, as a compiled call names it, in the
        // spellings the method this class runs may be declared with.
        std::vector<std::string> callSignatureCandidates(
            const std::string& methodName,
            const std::string& typeSignature) const;

        // The nearest non-abstract method `methodName` with one of the
        // `signatures`, else the only non-abstract one of that arity.
        MethodLookupResult findMethodForSignatures(
            const std::string& methodName,
            const std::vector<std::string>& signatures,
            size_t argCount) const;

        // MYT-550: the instance method this class runs for `declared` (an
        // instance method of this class, an ancestor or an interface it
        // implements): the nearest non-abstract method with the same name and
        // type signature (generic substitution as compiled calls), else the
        // only one of that arity. `method` is null when neither exists.
        MethodLookupResult findOverrideOf(const MethodDefinition& declared) const;

        // Polymorphic field lookup (search in parent classes)
        std::shared_ptr<FieldDefinition> getFieldInHierarchy(const std::string& fieldName) const;

        // NEW: Get field owner class in hierarchy
        // Returns the ClassDefinition that owns the field (important for access control)
        // Pass 'self' as the first parameter when calling from a shared_ptr
        std::shared_ptr<ClassDefinition> getFieldOwnerInHierarchy(
            const std::string& fieldName,
            std::shared_ptr<ClassDefinition> self) const;

        // Inheritance chain traversal
        std::vector<std::shared_ptr<ClassDefinition>> getInheritanceChain() const;

        // NEW: Final modifier methods
        bool isFinal() const { return finalClass; }
        void setFinal(bool isFinal) { finalClass = isFinal; }

        // NEW: Abstract modifier methods
        bool isAbstract() const { return abstractClass; }
        void setAbstract(bool isAbstract) { abstractClass = isAbstract; }

        // NEW: Value class modifier methods
        bool isValueClass() const { return valueClass; }
        void setValueClass(bool isValue) { valueClass = isValue; }

        // Abstract method management
        void addAbstractMethod(const std::string& methodName) { abstractMethods.insert(methodName); }
        void removeAbstractMethod(const std::string& methodName) { abstractMethods.erase(methodName); }
        bool isMethodAbstract(const std::string& methodName) const { return abstractMethods.count(methodName) > 0; }
        const std::unordered_set<std::string>& getAbstractMethods() const { return abstractMethods; }

        // Check if all abstract methods from parent are implemented
        std::vector<std::string> getUnimplementedAbstractMethods() const;
        bool hasAllAbstractMethodsImplemented() const;

        // NEW: Annotation methods
        const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>& getAnnotations() const
        {
            return annotations;
        }

        void addAnnotation(std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotation)
        {
            annotations.push_back(annotation);
        }

        bool hasAnnotation(const std::string& annotationName) const;
        std::shared_ptr<ast::nodes::annotations::AnnotationNode> getAnnotation(const std::string& annotationName) const;

        // Reflection support: get modifier flags as bitmask (lib/reflect/Modifier.mt)
        // PUBLIC=1 or PRIVATE=2 (the top-level visibility), FINAL=16,
        // ABSTRACT=32, VALUE=256. MYT-546: VALUE was 64, ASYNC's bit.
        int getModifierFlags() const {
            int flags = visibility == ast::VisibilityModifier::PRIVATE ? 2 : 1;
            if (finalClass) flags |= 16;
            if (abstractClass) flags |= 32;
            if (valueClass) flags |= 256;
            return flags;
        }

        // Phase 6 (IC): Field index infrastructure for inline caching
        void buildFieldIndexMap() const;
        size_t getFieldIndex(const std::string& fieldName) const;
        size_t getIndexedFieldCount() const;
        // Whether objects of the two classes hold the same fields in the same
        // slots. Two versions of a reloaded class need not.
        bool hasFieldsOf(const ClassDefinition& other) const;
        const std::unordered_map<std::string, size_t>& getFieldIndexMap() const;

        // Phase 4 (allocation perf): reverse of getFieldIndex — O(1) index-to-name
        // lookup for the setFieldByIndex hot path (needed to keep the fieldValues
        // map in sync after a direct fieldVector write without iterating the
        // indexMap linearly).
        const std::vector<std::string>& getFieldIndexToName() const;

        // MYT-212: slot owned by THIS class for fieldName, ignoring any
        // shadowed inherited entry. SIZE_MAX if this class does not declare
        // fieldName itself. Used by super.x and class-targeted GET_FIELD_TYPED
        // to read the parent's slot rather than the most-derived slot.
        size_t getOwnFieldIndex(const std::string& fieldName) const;

        // Phase 2 (allocation perf): set of this-class instance field names
        // that every constructor of this class definitely assigns before any
        // read. initializeObjectFields() consults this to skip redundant
        // default-init writes. Populated by ClassCompiler after constructor
        // AST analysis; empty set means "do full default-init" (safe fallback).
        bool shouldSkipDefaultInit(const std::string& fieldName) const
        {
            return skipDefaultInitFields.count(fieldName) > 0;
        }
        void setSkipDefaultInitFields(std::unordered_set<std::string> fields)
        {
            skipDefaultInitFields = std::move(fields);
            // Phase 3b: invalidate the trivially-skippable cache when the
            // skip set changes. The next isInitTriviallySkippable() call
            // recomputes lazily.
            initTriviallySkippableCached = false;
        }
        const std::unordered_set<std::string>& getSkipDefaultInitFields() const
        {
            return skipDefaultInitFields;
        }

        // Phase 3b: true when every instance field of THIS class (and its
        // parent chain) can be skipped at default-init time — i.e. every
        // non-final field is in skipDefaultInitFields, and the parent class
        // (if any) is also trivially skippable. Lets the alloc hot path
        // bypass the per-field walk in initializeObjectFields entirely.
        //
        // Lazily computed on first call and cached. Cache is invalidated by
        // setSkipDefaultInitFields (called from ClassCompiler after AST
        // analysis); other mutations to the field set (parent reassignment,
        // late field addition) should also call invalidateInitSkipCache to
        // keep this honest. Defined out-of-line in ClassDefinition.cpp so
        // the parent-class walk doesn't pull additional headers here.
        bool isInitTriviallySkippable() const;
        void invalidateInitSkipCache() const noexcept
        {
            initTriviallySkippableCached = false;
        }

        // MYT-556: the library and source file the class came from.
        const DefinitionOrigin& getOrigin() const { return origin; }
        void setOrigin(DefinitionOrigin value) { origin = std::move(value); }

    private:
        // PERFORMANCE: Method resolution cache - avoids repeated hierarchy traversals
        // Key: "methodName/argCount", Value: cached lookup result
        mutable std::unordered_map<std::string, MethodLookupResult> instanceMethodCache;

        // PERFORMANCE: Cached total field count (including inherited fields)
        mutable size_t cachedTotalFieldCount = 0;
        mutable bool totalFieldCountCached = false;

        // Phase 6 (IC): Field index map for O(1) indexed field access
        // Maps field name → stable integer index (includes inherited fields).
        // MYT-212: when a name is shadowed, fieldIndexMap[name] is the most-derived
        // (this class's) slot; the inherited slot is still present in
        // fieldIndexToName at its original position and reachable via the
        // parent's getOwnFieldIndex.
        mutable std::unordered_map<std::string, size_t> fieldIndexMap;
        mutable std::vector<std::string> fieldIndexToName;
        mutable std::unordered_map<std::string, size_t> ownFieldIndexMap;
        mutable bool fieldIndexMapBuilt = false;

        // Phase 2 (allocation perf): fields whose default-init NEW_OBJECT can skip.
        std::unordered_set<std::string> skipDefaultInitFields;

        // Phase 3b: lazily-computed flag for "every instance field of this
        // class and its parent chain can be skipped at default-init time".
        // Drives the alloc fast-path in ObjectInstanceHelper::initializeObjectFields.
        mutable bool initTriviallySkippable = false;
        mutable bool initTriviallySkippableCached = false;

        // MYT-556: last, so the hot fields above keep their offsets.
        DefinitionOrigin origin;
        bool unloaded = false;
        std::shared_ptr<ClassDefinition> parentOfUnloaded;

        // Depth protection for interface and class inheritance chains
        static constexpr int MAX_INTERFACE_DEPTH = 20;
        static constexpr int MAX_INHERITANCE_DEPTH = 20;

        // Single-level check: this class's own implements-list (normalized +
        // base-name match) plus transitive interface-extends resolution.
        // The public registry overload walks the parent chain over this.
        bool implementsInterfaceOwnLevel(const std::string& interfaceName,
                                         std::shared_ptr<InterfaceRegistry> registry) const;

        // Helper method for transitive interface checking with depth protection
        // Requires InterfaceRegistry for complete transitive resolution
        bool implementsInterfaceTransitive(const std::string& interfaceName,
                                           std::unordered_set<std::string>& visited,
                                           int depth,
                                           std::shared_ptr<InterfaceRegistry> registry) const;

        // Helper methods for implementsInterfaceTransitive
        static std::string extractBaseTypeName(const std::string& typeName);
        static std::string normalizeGenericTypeName(const std::string& typeName);
        bool checkDirectInterfaceMatch(const std::string& interfaceName,
                                       const std::string& implementedInterface,
                                       std::unordered_set<std::string>& visited,
                                       std::shared_ptr<InterfaceRegistry> registry) const;

        // Template helper for traversing parent class hierarchy
        template <typename Func>
        std::shared_ptr<MethodDefinition> traverseHierarchyForMethod(Func findFunc) const
        {
            auto current = parentClass.lock();
            int depth = 0;

            while (current && depth < MAX_INHERITANCE_DEPTH)
            {
                auto method = findFunc(current.get());
                if (method)
                {
                    return method;
                }
                current = current->parentClass.lock();
                depth++;
            }

            return nullptr;
        }
    };
}
