#pragma once

#include "MemberHits.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace environment { class Environment; }
namespace environment::registry { class ClassRegistry; }
namespace runtimeTypes::klass
{
    class ClassDefinition;
    class InterfaceDefinition;
    class InterfaceRegistry;
}

namespace mtype::lsp::analysis
{
    struct ClassLink
    {
        std::shared_ptr<const runtimeTypes::klass::ClassDefinition> cls;
        TypeArgMap typeArgs;  // cls's own generic params, as bound from the start type
        int depth = 0;        // 0 = the start class
    };

    struct InterfaceLink
    {
        const runtimeTypes::klass::InterfaceDefinition* iface = nullptr;
        TypeArgMap typeArgs;
    };

    enum class MemberScope { Instance, Static };

    // MYT-425 — read-only view of a document's type hierarchy, walked BY NAME.
    //
    // The LSP never links ClassDefinition::parentClass (registerInheritance /
    // setParentClass): the @Override checker in DocumentManager stays quiet
    // only because parents are unlinked, and imported ClassDefinitions are
    // shared across documents. So every query here resolves parents through
    // getParentClassName() + registry lookups, strips generic arguments the
    // way the compiler does (ClassRegistrar_Linking.cpp — cut at the first
    // '<'), and NEVER mutates a definition.
    //
    // `Object` is the implicit root of every class chain. A registry `Object`
    // (declared or imported) wins; otherwise implicitObjectClass() stands in.
    // The built-in Promise is a class under Object too (implicitPromiseClass()).
    // Interfaces and arrays have no parent class: any array spelling ("Foo[]",
    // "Box<Int>[]") resolves to implicitArrayClass(), a root whose only own
    // member is `length` (MYT-496). Their methods() still list Object's, which
    // the compiler accepts on every receiver (MYT-723), getClass() included
    // (MYT-547: also when lib/Object.mt, which does not declare it, is the
    // registry Object), typed Class.
    //
    // Walks are bounded by kMaxDepth and guarded against cycles.
    class TypeHierarchy
    {
    public:
        // MYT-425 AC. Deliberately looser than the engine's 20-level lookup
        // guard (ClassDefinition MAX_INHERITANCE_DEPTH) — the LSP must not
        // hide members of a deep-but-valid hierarchy the parser accepted.
        static constexpr int kMaxDepth = 32;

        // Return false to stop the walk.
        using ClassVisitor = std::function<bool(const ClassLink&)>;
        using InterfaceVisitor = std::function<void(const InterfaceLink&)>;

        TypeHierarchy(std::shared_ptr<environment::registry::ClassRegistry> classes,
                      std::shared_ptr<runtimeTypes::klass::InterfaceRegistry> interfaces);
        explicit TypeHierarchy(const environment::Environment& environment);

        // Drops a trailing `?` and everything from the first `<`.
        static std::string baseName(const std::string& typeName);

        // Array spellings give implicitArrayClass(); anything else is looked
        // up by base name (generic arguments and `?` dropped).
        std::shared_ptr<const runtimeTypes::klass::ClassDefinition> findClass(const std::string& name) const;
        std::shared_ptr<const runtimeTypes::klass::InterfaceDefinition> findInterface(const std::string& name) const;
        bool isKnownType(const std::string& name) const;  // class, interface or Object

        // Stripped parent name; "Object" when the class has no `extends`;
        // "" for a root (Object, arrays) or an unknown class.
        std::string parentOf(const std::string& className) const;

        // The `extends` clause as a receiver type — generic arguments KEPT and
        // bound from `className`'s own ("Mid<Apple>" with `class Mid<X>
        // extends Box<X>` gives "Box<Apple>"). What `super` refers to inside
        // `className`. "Object" without `extends`; "" for a root or unknown.
        std::string superTypeOf(const std::string& className) const;
        bool isSameOrSubclass(const std::string& candidate, const std::string& ancestor) const;

        // Most-derived first, ending at Object. A parent missing from the
        // registry (unresolved import) continues straight to Object.
        // Generic arguments on `className` (e.g. "Box<Int>") seed the start
        // class's bindings.
        void forEachClass(const std::string& className, const ClassVisitor& visit) const;

        // Every interface reachable from `interfaceType`, each once, an
        // interface always before the interfaces it extends.
        void forEachInterface(const std::string& interfaceType, const InterfaceVisitor& visit) const;

        // Every interface implemented anywhere along `className`'s chain.
        void forEachInterfaceOf(const std::string& className, const InterfaceVisitor& visit) const;

        // All members callable on `receiverType`, most-derived first, an
        // override listed once (owned by the most-derived declarer). Static
        // scope covers the receiver class only — the runtime resolves
        // `Child::m()` in Child alone (FunctionExecutor_Static.cpp).
        // Abstract classes also get the methods of their interfaces.
        // Visibility is NOT filtered here; callers know the access context.
        std::vector<MethodHit> methods(const std::string& receiverType, MemberScope scope) const;
        std::vector<MethodHit> methodsNamed(const std::string& receiverType,
                                            const std::string& name,
                                            MemberScope scope) const;
        std::vector<FieldHit> fields(const std::string& receiverType, MemberScope scope) const;
        std::optional<FieldHit> fieldNamed(const std::string& receiverType,
                                           const std::string& name,
                                           MemberScope scope) const;

        // Declaring class/interface of `member` as seen from `receiverType`
        // (instance methods, static methods, instance fields, static fields,
        // in that order). "" when not found.
        std::string declaringTypeOf(const std::string& receiverType, const std::string& member) const;

    private:
        TypeArgMap bindTypeArgs(const runtimeTypes::klass::ClassDefinition& cls,
                                const std::vector<std::string>& args) const;
        std::pair<std::string, TypeArgMap> parentLink(const runtimeTypes::klass::ClassDefinition& cls,
                                                      const TypeArgMap& typeArgs) const;
        void appendClassMethods(const std::string& receiverType, MemberScope scope,
                                std::vector<MethodHit>& out,
                                std::unordered_set<std::string>& seen) const;
        static void appendInterfaceMethods(const InterfaceLink& link, int depth,
                                           std::vector<MethodHit>& out,
                                           std::unordered_set<std::string>& seen);
        // Object's methods are callable on every receiver (MYT-723: interfaces
        // and arrays too), getClass() always among them (MYT-547): ranked
        // last, unless the walk already found them.
        void appendObjectMethods(std::vector<MethodHit>& out, std::unordered_set<std::string>& seen) const;

        std::shared_ptr<environment::registry::ClassRegistry> classes_;
        std::shared_ptr<runtimeTypes::klass::InterfaceRegistry> interfaces_;
    };
}
