#include "TypeHierarchy.hpp"

#include "ImplicitArrayClass.hpp"
#include "ImplicitObjectClass.hpp"
#include "ImplicitPromiseClass.hpp"
#include "InterfaceHierarchyWalker.hpp"
#include "TypeNames.hpp"

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/ClassRegistry.hpp"
#include "../../../mType/environment/registry/InterfaceDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceRegistry.hpp"
#include "../../../mType/types/TypeSubstitutionService.hpp"

#include <algorithm>

namespace mtype::lsp::analysis
{
    namespace
    {
        std::string trimmed(const std::string& text)
        {
            const auto first = text.find_first_not_of(" \t");
            if (first == std::string::npos) return {};
            const auto last = text.find_last_not_of(" \t");
            return text.substr(first, last - first + 1);
        }

        std::string withoutNullable(std::string typeName)
        {
            while (!typeName.empty() && typeName.back() == '?') typeName.pop_back();
            return typeName;
        }

        // Object, and the implicit Array (which has no parent class — see
        // ImplicitArrayClass.hpp), end every class walk.
        bool isHierarchyRoot(const runtimeTypes::klass::ClassDefinition& cls)
        {
            return cls.getName() == kObjectClassName || &cls == implicitArrayClass().get();
        }
    }

    TypeHierarchy::TypeHierarchy(std::shared_ptr<environment::registry::ClassRegistry> classes,
                                 std::shared_ptr<runtimeTypes::klass::InterfaceRegistry> interfaces)
        : classes_(std::move(classes)), interfaces_(std::move(interfaces)) {}

    TypeHierarchy::TypeHierarchy(const environment::Environment& environment)
        : TypeHierarchy(environment.getClassRegistry(), environment.getInterfaceRegistry()) {}

    std::string TypeHierarchy::baseName(const std::string& typeName)
    {
        std::string base = withoutNullable(typeName);
        if (auto angle = base.find('<'); angle != std::string::npos) base.resize(angle);
        return trimmed(base);
    }

    std::shared_ptr<const runtimeTypes::klass::ClassDefinition>
    TypeHierarchy::findClass(const std::string& name) const
    {
        // Before baseName: "Box<Int>[]" must not be cut down to "Box".
        if (isArrayTypeName(name)) return implicitArrayClass();
        const std::string base = baseName(name);
        if (base.empty()) return nullptr;
        if (classes_) {
            if (auto cls = classes_->findClass(base)) return cls;
        }
        if (base == kObjectClassName) return implicitObjectClass();
        if (base == kPromiseClassName && !findInterface(base)) return implicitPromiseClass();
        return nullptr;
    }

    std::shared_ptr<const runtimeTypes::klass::InterfaceDefinition>
    TypeHierarchy::findInterface(const std::string& name) const
    {
        const std::string base = baseName(name);
        if (base.empty() || !interfaces_) return nullptr;
        return interfaces_->findInterface(base);
    }

    bool TypeHierarchy::isKnownType(const std::string& name) const
    {
        return findClass(name) != nullptr || findInterface(name) != nullptr;
    }

    std::string TypeHierarchy::parentOf(const std::string& className) const
    {
        auto cls = findClass(className);
        if (!cls || isHierarchyRoot(*cls)) return {};
        if (!cls->hasParentClass()) return kObjectClassName;
        return baseName(cls->getParentClassName());
    }

    std::string TypeHierarchy::superTypeOf(const std::string& className) const
    {
        auto cls = findClass(className);
        if (!cls || isHierarchyRoot(*cls)) return {};
        if (!cls->hasParentClass()) return kObjectClassName;
        // Bind the class's own arguments first, so `Mid<Apple>` (declared
        // `class Mid<X> extends Box<X>`) yields `Box<Apple>`; seen unbound
        // (`this`'s class inside its own body) the clause stays `Box<X>`.
        const ::types::TypeSubstitutionService subst;
        const TypeArgMap typeArgs = bindTypeArgs(*cls, subst.extractTypeArguments(withoutNullable(className)));
        return trimmed(substituteTypeName(cls->getParentClassName(), typeArgs));
    }

    bool TypeHierarchy::isSameOrSubclass(const std::string& candidate, const std::string& ancestor) const
    {
        const std::string target = baseName(ancestor);
        if (target.empty()) return false;
        bool found = false;
        forEachClass(candidate, [&](const ClassLink& link) {
            found = link.cls->getName() == target;
            return !found;
        });
        return found;
    }

    TypeArgMap TypeHierarchy::bindTypeArgs(const runtimeTypes::klass::ClassDefinition& cls,
                                           const std::vector<std::string>& args) const
    {
        // Positional, up to the shorter list — what the compiler does
        // (ClassRegistrar_Metadata.cpp parseAndStoreTypeSubstitutions).
        TypeArgMap bound;
        const auto& params = cls.getGenericParameters();
        const std::size_t count = std::min(params.size(), args.size());
        for (std::size_t i = 0; i < count; ++i) {
            bound[params[i].name] = args[i];
        }
        return bound;
    }

    std::pair<std::string, TypeArgMap> TypeHierarchy::parentLink(
        const runtimeTypes::klass::ClassDefinition& cls, const TypeArgMap& typeArgs) const
    {
        if (!cls.hasParentClass()) return {kObjectClassName, {}};

        // Resolve the `extends` clause against the child's own bindings first,
        // so `Mid<X> extends Box<X>` seen as `Mid<Apple>` reaches `Box<Apple>`.
        const ::types::TypeSubstitutionService subst;
        const auto [rawBase, args] =
            subst.parseGenericTypeName(substituteTypeName(cls.getParentClassName(), typeArgs));
        const std::string parentName = baseName(rawBase);
        auto parent = findClass(parentName);
        if (!parent) return {parentName, {}};
        return {parentName, bindTypeArgs(*parent, args)};
    }

    void TypeHierarchy::forEachClass(const std::string& className, const ClassVisitor& visit) const
    {
        auto cls = findClass(className);
        if (!cls) return;
        std::string name = cls->getName();

        const ::types::TypeSubstitutionService subst;
        TypeArgMap typeArgs = bindTypeArgs(*cls, subst.extractTypeArguments(withoutNullable(className)));
        std::unordered_set<std::string> seen;

        for (int depth = 0; cls && depth <= kMaxDepth; ++depth) {
            if (!seen.insert(name).second) return;  // inheritance cycle
            if (!visit(ClassLink{cls, typeArgs, depth})) return;
            if (isHierarchyRoot(*cls)) return;

            auto [parentName, parentArgs] = parentLink(*cls, typeArgs);
            cls = findClass(parentName);
            if (!cls) {
                // Unresolved parent: every class is still an Object.
                parentName = kObjectClassName;
                parentArgs.clear();
                cls = findClass(parentName);
            }
            name = std::move(parentName);
            typeArgs = std::move(parentArgs);
        }
    }

    void TypeHierarchy::forEachInterface(const std::string& interfaceType, const InterfaceVisitor& visit) const
    {
        if (!interfaces_) return;

        // walkInterfaceHierarchy visits parents before children, and an
        // ancestor again for other type arguments. Keeping each interface's first visit
        // and reversing gives "every interface before what it extends".
        std::vector<InterfaceLink> order;
        std::unordered_set<std::string> seen;
        const ::types::TypeSubstitutionService subst;
        walkInterfaceHierarchy(withoutNullable(interfaceType), interfaces_, subst,
            [&](const runtimeTypes::klass::InterfaceDefinition& iface,
                const std::unordered_map<std::string, std::string>& substitutions) {
                if (seen.insert(iface.getName()).second) {
                    order.push_back(InterfaceLink{&iface, substitutions});
                }
            });
        for (auto it = order.rbegin(); it != order.rend(); ++it) {
            visit(*it);
        }
    }

    void TypeHierarchy::forEachInterfaceOf(const std::string& className, const InterfaceVisitor& visit) const
    {
        std::unordered_set<std::string> seen;
        forEachClass(className, [&](const ClassLink& link) {
            for (const auto& raw : link.cls->getImplementedInterfaces()) {
                forEachInterface(substituteTypeName(raw, link.typeArgs), [&](const InterfaceLink& iface) {
                    if (seen.insert(iface.iface->getName()).second) visit(iface);
                });
            }
            return true;
        });
    }

    // Methods as they are found, an override once. With `only` set just the
    // methods of that name: a hit is costly to make, and a receiver has many.
    struct TypeHierarchy::MethodList
    {
        const std::string* only = nullptr;
        std::vector<MethodHit> hits;
        std::unordered_set<std::string> seen;

        bool takes(const std::string& name) const { return !only || *only == name; }

        // Those of one class in their `order`; a single name is looked up.
        template <typename MethodsByName, typename Visit>
        void forEachOf(const MethodsByName& methodsByName, const std::vector<std::string>& order, Visit visit) const
        {
            const auto visitNamed = [&](const std::string& name) {
                const auto it = methodsByName.find(name);
                if (it == methodsByName.end()) return;
                for (const auto& method : it->second) {
                    if (method) visit(method);
                }
            };
            if (only) visitNamed(*only);
            else for (const auto& name : order) visitNamed(name);
        }

        void add(MethodHit hit, int depth)
        {
            hit.depth = depth;
            if (seen.insert(overrideKey(hit)).second) hits.push_back(std::move(hit));
        }
    };

    void TypeHierarchy::appendClassMethods(const std::string& receiverType, MemberScope scope, MethodList& out) const
    {
        const bool isStatic = scope == MemberScope::Static;
        forEachClass(receiverType, [&](const ClassLink& link) {
            const auto& cls = *link.cls;
            const auto& methodsByName = isStatic ? cls.getStaticMethods() : cls.getInstanceMethods();
            const auto& order = isStatic ? cls.getStaticMethodOrder() : cls.getInstanceMethodOrder();
            out.forEachOf(methodsByName, order, [&](const auto& method) {
                out.add(makeMethodHit(cls.getName(), method, link.typeArgs), link.depth);
            });
            return !isStatic;  // statics: the receiver class only
        });
    }

    void TypeHierarchy::appendInterfaceMethods(const InterfaceLink& link, int depth, MethodList& out)
    {
        for (const auto& signature : link.iface->getMethodSignatures()) {
            if (!out.takes(signature.name)) continue;
            out.add(makeSignatureHit(link.iface->getName(), signature, link.typeArgs), depth);
        }
    }

    void TypeHierarchy::appendObjectMethods(MethodList& out) const
    {
        // The registry's Object first; the implicit one adds getClass(), which
        // lib/Object.mt does not declare.
        for (const auto& object : {findClass(kObjectClassName), implicitObjectClass()}) {
            out.forEachOf(object->getInstanceMethods(), object->getInstanceMethodOrder(), [&](const auto& method) {
                out.add(makeMethodHit(kObjectClassName, method, {}), kMaxDepth + 2);
            });
        }
    }

    std::vector<MethodHit> TypeHierarchy::methods(const std::string& receiverType, MemberScope scope) const
    {
        MethodList out;
        collectMethods(receiverType, scope, out);
        return std::move(out.hits);
    }

    void TypeHierarchy::collectMethods(const std::string& receiverType, MemberScope scope, MethodList& out) const
    {
        if (auto cls = findClass(receiverType)) {
            appendClassMethods(receiverType, scope, out);
            // MYT-425 AC: abstract classes also list the interface methods
            // they haven't implemented (an implemented one collapses into the
            // class's own declaration via the override key). MYT-497: ranked
            // after the whole class chain, Object included.
            if (scope == MemberScope::Instance && cls->isAbstract()) {
                forEachInterfaceOf(receiverType, [&](const InterfaceLink& link) {
                    appendInterfaceMethods(link, kMaxDepth + 1, out);
                });
            }
            if (scope == MemberScope::Instance) appendObjectMethods(out);  // MYT-547, MYT-723
            return;
        }
        if (scope == MemberScope::Instance) {
            // MYT-497: the receiver interface's own signatures rank first.
            const std::string own = baseName(receiverType);
            bool isInterface = false;
            forEachInterface(receiverType, [&](const InterfaceLink& link) {
                isInterface = true;
                appendInterfaceMethods(link, link.iface->getName() == own ? 0 : 1, out);
            });
            if (isInterface) appendObjectMethods(out);  // MYT-547, MYT-723
        }
    }

    std::vector<MethodHit> TypeHierarchy::methodsNamed(const std::string& receiverType,
                                                       const std::string& name,
                                                       MemberScope scope) const
    {
        MethodList out;
        out.only = &name;
        collectMethods(receiverType, scope, out);
        return std::move(out.hits);
    }

    std::vector<FieldHit> TypeHierarchy::fields(const std::string& receiverType, MemberScope scope) const
    {
        std::vector<FieldHit> out;
        std::unordered_set<std::string> seen;
        const bool isStatic = scope == MemberScope::Static;
        forEachClass(receiverType, [&](const ClassLink& link) {
            const auto& cls = *link.cls;
            const auto& fieldsByName = isStatic ? cls.getStaticFields() : cls.getInstanceFields();
            const auto& order = isStatic ? cls.getStaticFieldOrder() : cls.getInstanceFieldOrder();
            for (const auto& fieldName : order) {
                auto it = fieldsByName.find(fieldName);
                if (it == fieldsByName.end() || !it->second) continue;
                // A redeclared field shadows the parent's: most-derived wins.
                if (seen.insert(fieldName).second) {
                    FieldHit hit = makeFieldHit(cls.getName(), it->second, link.typeArgs);
                    hit.depth = link.depth;
                    out.push_back(std::move(hit));
                }
            }
            return !isStatic;
        });
        return out;
    }

    std::optional<FieldHit> TypeHierarchy::fieldNamed(const std::string& receiverType,
                                                      const std::string& name,
                                                      MemberScope scope) const
    {
        std::optional<FieldHit> found;
        const bool isStatic = scope == MemberScope::Static;
        forEachClass(receiverType, [&](const ClassLink& link) {
            const auto& cls = *link.cls;
            const auto& fieldsByName = isStatic ? cls.getStaticFields() : cls.getInstanceFields();
            const auto it = fieldsByName.find(name);
            if (it == fieldsByName.end() || !it->second) return !isStatic;
            found = makeFieldHit(cls.getName(), it->second, link.typeArgs);
            found->depth = link.depth;
            return false;
        });
        return found;
    }

    std::string TypeHierarchy::declaringTypeOf(const std::string& receiverType, const std::string& member) const
    {
        for (const auto scope : {MemberScope::Instance, MemberScope::Static}) {
            auto hits = methodsNamed(receiverType, member, scope);
            if (!hits.empty()) return hits.front().owner;
        }
        for (const auto scope : {MemberScope::Instance, MemberScope::Static}) {
            if (auto field = fieldNamed(receiverType, member, scope)) return field->owner;
        }
        return {};
    }
}
