#include "InterfaceRegistrar.hpp"
#include <cstddef>
#include <optional>
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../types/SupertypeProjector.hpp"

// The implements-check (MYT-594/595). Runs after parent classes are linked:
// - every method of the interface's full `extends` closure is required, with
//   generic arguments substituted through each `extends` link (MYT-595);
// - a method inherited from a base class satisfies it, with the base's type
//   parameters mapped into the implementing class's scope (MYT-594).
// MYT-581: method lookup is by name plus parameter count, most-derived
// declaring class first, so an interface may overload a name by arity and a
// class may declare extra overloads in any order.
//
// MYT-607: the type-argument substitution itself is SupertypeProjector's
// (bindParameters / substitutedSupertypes / ownerBindings), shared with the
// assignability checks. This file keeps only the walk's policy: its error
// reporting, its order, and its "each interface once" de-duplication.

namespace vm::compiler::registration
{
    namespace
    {
        // Interface hierarchies are cycle-checked at registration; this only
        // guards definitions loaded from bytecode.
        constexpr int kMaxInterfaceClosureDepth = 20;
        constexpr int kMaxClassChainDepth = 100;

        // Removes spaces so "Function<String, Bool>" equals "Function<String,Bool>".
        std::string normalizeTypeString(const std::string& typeStr)
        {
            std::string normalized;
            normalized.reserve(typeStr.size());
            for (char c : typeStr)
            {
                if (c != ' ')
                {
                    normalized += c;
                }
            }
            return normalized;
        }

        // MYT-499: whether two types are the same apart from `?`. The outer
        // `?`, declared or from a binding (T bound to `Apple?`), is judged by
        // the nullability rules; a nested one never causes a mismatch, as in
        // an assignment.
        bool sameTypeApartFromNullability(const std::string& left, const std::string& right)
        {
            using ::types::TypeConversionUtils;
            const auto compared = [](const std::string& type) {
                return TypeConversionUtils::eraseNullableArguments(
                    TypeConversionUtils::stripNullable(normalizeTypeString(type)));
            };
            return compared(left) == compared(right);
        }

        std::string viaSuffix(const std::string& viaName)
        {
            return viaName.empty() ? std::string() : " (via '" + viaName + "')";
        }

        // The class as seen from inside itself: "Cls<T1,T2>", or "Cls" when
        // it is not generic. Projecting it onto an ancestor gives the
        // ancestor's type parameters in the class's own scope.
        std::string selfType(const runtimeTypes::klass::ClassDefinition& classDef)
        {
            const auto& parameters = classDef.getGenericParameters();
            std::string self = classDef.getName();
            if (parameters.empty())
            {
                return self;
            }
            self += '<';
            for (size_t i = 0; i < parameters.size(); ++i)
            {
                if (i > 0) self += ',';
                self += parameters[i].name;
            }
            self += '>';
            return self;
        }

        // The declaration of `methodName` with `arity` parameters, else the
        // first one with that name, else `fallback`.
        ast::SourceLocation findMethodLocation(
            ast::ClassNode* classNode,
            const std::string& methodName,
            size_t arity,
            const ast::SourceLocation& fallback)
        {
            if (!classNode) return fallback;
            const ast::SourceLocation* firstByName = nullptr;
            for (const auto& methodNodePtr : classNode->getMethods())
            {
                auto* methodNode = dynamic_cast<ast::nodes::classes::MethodNode*>(methodNodePtr.get());
                if (!methodNode || methodNode->getName() != methodName) continue;
                if (methodNode->getParameterCount() == arity) return methodNode->getLocation();
                if (!firstByName) firstByName = &methodNode->getLocation();
            }
            return firstByName ? *firstByName : fallback;
        }

        // Parameter count without the implicit `this`.
        size_t userArity(const runtimeTypes::klass::MethodDefinition& method)
        {
            const size_t count = method.getParameters().size();
            return (!method.isStatic() && count > 0) ? count - 1 : count;
        }

        // The overload of `methodName` declared by `owner` itself (instance
        // methods first, then static), matching `arity` when one is given.
        std::shared_ptr<runtimeTypes::klass::MethodDefinition> ownOverload(
            const runtimeTypes::klass::ClassDefinition& owner,
            const std::string& methodName,
            std::optional<size_t> arity)
        {
            if (!arity) return owner.getMethod(methodName);
            for (const auto& overloads : {owner.getAllInstanceMethodOverloads(methodName),
                                          owner.getAllStaticMethodOverloads(methodName)})
            {
                for (const auto& method : overloads)
                {
                    if (method && userArity(*method) == *arity) return method;
                }
            }
            return nullptr;
        }

        // How many overloads of `methodName` the class and its ancestors declare.
        size_t overloadCount(std::shared_ptr<runtimeTypes::klass::ClassDefinition> current,
                             const std::string& methodName)
        {
            size_t count = 0;
            for (int depth = 0; current && depth <= kMaxClassChainDepth; ++depth)
            {
                count += current->getAllInstanceMethodOverloads(methodName).size() +
                         current->getAllStaticMethodOverloads(methodName).size();
                current = current->getParentClass();
            }
            return count;
        }
    }

    void InterfaceRegistrar::validateInterfaceImplementations(
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
        ast::ClassNode* classNode
    )
    {
        if (!environment->getInterfaceRegistry()) {
            return; // No interface registry, skip validation
        }

        const ast::SourceLocation classLocation = classNode ? classNode->getLocation() : ast::SourceLocation();

        // Direct `implements` entries first, in declaration order: resolution
        // errors and own-signature errors keep their pre-MYT-595 order.
        std::vector<RequiredInterface> direct;
        std::unordered_set<std::string> seen;
        for (const auto& entry : classDef->getImplementedInterfaces())
        {
            RequiredInterface required = resolveImplementsEntry(entry, classLocation);
            validateRequiredMethods(classDef, classNode, required);
            seen.insert(normalizeTypeString(required.displayName));
            direct.push_back(std::move(required));
        }

        // MYT-595: then every interface reached through `extends`, each once.
        std::vector<RequiredInterface> parents;
        for (const auto& required : direct)
        {
            appendParentInterfaces(required, parents, seen, 0);
        }
        for (const auto& required : parents)
        {
            validateRequiredMethods(classDef, classNode, required);
        }
    }

    InterfaceRegistrar::RequiredInterface InterfaceRegistrar::resolveImplementsEntry(
        const std::string& entry,
        const ast::SourceLocation& classLocation
    ) const
    {
        auto [baseInterfaceName, typeArguments] = parseGenericInterfaceName(entry);

        // Object is a built-in base class, not an interface
        if (baseInterfaceName == "Object") {
            throw errors::TypeException(
                "Object is a class, not an interface. All classes implicitly inherit from Object.",
                classLocation
            );
        }

        auto interfaceDef = environment->getInterfaceRegistry()->findInterface(baseInterfaceName);
        if (!interfaceDef) {
            throw errors::TypeException("Interface '" + baseInterfaceName + "' not found", classLocation);
        }

        const auto& interfaceGenericParams = interfaceDef->getGenericParameters();
        if (typeArguments.size() != interfaceGenericParams.size()) {
            throw errors::TypeException(
                "Interface '" + baseInterfaceName + "' expects " +
                std::to_string(interfaceGenericParams.size()) + " type arguments but got " +
                std::to_string(typeArguments.size()),
                classLocation
            );
        }

        // The arity was checked above, so the binding always exists.
        const types::SupertypeProjector projector(*environment);
        RequiredInterface required;
        required.def = interfaceDef;
        required.displayName = entry;
        required.substitutions = projector.bindParameters(baseInterfaceName, typeArguments).value_or(SubstitutionMap{});
        return required;
    }

    void InterfaceRegistrar::appendParentInterfaces(
        const RequiredInterface& node,
        std::vector<RequiredInterface>& out,
        std::unordered_set<std::string>& seen,
        int depth
    ) const
    {
        if (depth >= kMaxInterfaceClosureDepth) return;

        auto interfaceRegistry = environment->getInterfaceRegistry();
        const types::SupertypeProjector projector(*environment);
        // "Coll<T>" in Lst's scope -> "Coll<Int>" in the class's scope.
        for (const auto& resolved : projector.substitutedSupertypes(node.def->getName(), node.substitutions))
        {
            if (!seen.insert(normalizeTypeString(resolved)).second) continue;

            auto [baseName, typeArguments] = parseGenericInterfaceName(resolved);
            auto parentDef = interfaceRegistry->findInterface(baseName);
            if (!parentDef) continue; // registration already rejects unknown parents

            RequiredInterface parent;
            parent.def = parentDef;
            parent.displayName = resolved;
            parent.viaName = node.viaName.empty() ? node.displayName : node.viaName;
            // A raw or wrong-arity `extends` leaves the parent's parameters
            // unbound (written as declared); the walk still requires it.
            parent.substitutions = projector.bindParameters(baseName, typeArguments).value_or(SubstitutionMap{});

            out.push_back(parent);
            // Recurse on the local copy: push_back may reallocate `out`.
            appendParentInterfaces(parent, out, seen, depth + 1);
        }
    }

    InterfaceRegistrar::ImplementingMethod InterfaceRegistrar::findImplementingMethod(
        const ClassDefPtr& classDef,
        const std::string& methodName,
        std::optional<size_t> arity
    ) const
    {
        ImplementingMethod found;
        ClassDefPtr current = classDef;
        for (int depth = 0; current && depth <= kMaxClassChainDepth; ++depth)
        {
            if (auto method = ownOverload(*current, methodName, arity)) {
                found.method = method;
                found.declaringClass = current;
                found.inherited = (current != classDef);
                if (found.inherited) {
                    // The declaring class's type parameters in the class's
                    // scope, e.g. ArrayColl<T> extends AbstractColl<T>:
                    // {E -> T}. A raw `extends` on the way leaves them as
                    // written (empty scope).
                    found.classScope = types::SupertypeProjector(*environment)
                        .ownerBindings(selfType(*classDef), current->getName())
                        .value_or(SubstitutionMap{});
                }
                return found;
            }
            current = current->getParentClass();
        }
        return found;
    }

    void InterfaceRegistrar::validateRequiredMethods(
        const ClassDefPtr& classDef,
        ast::ClassNode* classNode,
        const RequiredInterface& required
    ) const
    {
        // Every signature, including same-name overloads.
        for (const auto& signature : required.def->getMethodSignatures()) {
            validateRequiredMethod(classDef, classNode, required, signature);
        }
    }

    void InterfaceRegistrar::validateRequiredMethod(
        const ClassDefPtr& classDef,
        ast::ClassNode* classNode,
        const RequiredInterface& required,
        const runtimeTypes::klass::MethodSignature& signature
    ) const
    {
        const ast::SourceLocation classLocation = classNode ? classNode->getLocation() : ast::SourceLocation();
        const size_t arity = signature.parameters.size();
        const ast::SourceLocation methodLocation = findMethodLocation(classNode, signature.name, arity, classLocation);
        ImplementingMethod impl = findImplementingMethod(classDef, signature.name, arity);

        // MYT-581: no overload with the interface's parameter count.
        if (!impl.method) {
            impl = findImplementingMethod(classDef, signature.name, std::nullopt);
            if (impl.method && overloadCount(classDef, signature.name) > 1) {
                throw errors::TypeException(
                    "Class '" + classDef->getName() + "' has no overload of method '" + signature.name +
                    "' with " + std::to_string(arity) + " parameters, which interface '" +
                    required.displayName + "' requires" + viaSuffix(required.viaName),
                    methodLocation
                );
            }
            // A single overload of another arity: validateParameters words it
            // as before ("has N parameters but interface ... requires M").
        }

        // An inherited abstract method implements nothing for a concrete class.
        if (!impl.method || (impl.method->isAbstract() && !classDef->isAbstract())) {
            throw errors::TypeException(
                "Class '" + classDef->getName() +
                "' must implement method '" + signature.name +
                "' from interface '" + required.displayName + "'" + viaSuffix(required.viaName),
                methodLocation
            );
        }

        const std::string suffix = viaSuffix(required.viaName) +
            (impl.inherited ? " (inherited from '" + impl.declaringClass->getName() + "')" : std::string());

        // Validate that interface methods are implemented as public
        if (impl.method->getAccessModifier() != ast::AccessModifier::PUBLIC) {
            throw errors::TypeException(
                "Method '" + signature.name + "' in class '" + classDef->getName() +
                "' must be public when implementing interface '" + required.displayName + "'" + suffix,
                methodLocation
            );
        }

        const TypeParameterMatch match = matchTypeParameters(classDef, required, signature, impl, suffix, methodLocation);
        validateReturnType(classDef, required, signature, impl, match, suffix, methodLocation);
        validateParameters(classDef, required, signature, impl, match, suffix, methodLocation);
    }

    void InterfaceRegistrar::validateReturnType(
        const ClassDefPtr& classDef,
        const RequiredInterface& required,
        const runtimeTypes::klass::MethodSignature& signature,
        const ImplementingMethod& impl,
        const TypeParameterMatch& match,
        const std::string& suffix,
        const ast::SourceLocation& location
    ) const
    {
        // toString() keeps generic arguments ("BinaryNode<T>", not "BinaryNode")
        const std::string interfaceReturnText = signature.returnType->toString();
        const std::string resolvedReturnType = interfaceTypeShown(interfaceReturnText, match);

        // Unified return type if available, otherwise the basic ValueType
        const std::string methodReturnText = impl.method->getUnifiedReturnType()
            ? impl.method->getUnifiedReturnType()->toString()
            : ::types::TypeConversionUtils::getTypeDisplayName(impl.method->getReturnType());
        const std::string methodReturnType = toClassScope(impl, methodReturnText);

        // MYT-630: compared with the methods' own type parameters matched by position.
        if (!sameTypeApartFromNullability(implTypeCompared(impl, methodReturnText, match),
                                          interfaceTypeCompared(interfaceReturnText, match))) {
            throw errors::TypeException(
                "Method '" + signature.name + "' in class '" + classDef->getName() +
                "' has return type '" + methodReturnType +
                "' but interface '" + required.displayName + "' requires '" +
                resolvedReturnType + "'" + suffix,
                location
            );
        }

        // MYT-596: `T?` is wider than `T`. A caller holding the interface
        // uses the result without a null check, so the implementation may not
        // return null there. The other way round (interface `T?`,
        // implementation `T`) is sound and stays allowed. A type string
        // ends in `?` only when a binding put it there (MYT-499).
        using ::types::TypeConversionUtils;
        const bool implNullable =
            impl.method->isReturnNullable() || TypeConversionUtils::isNullableType(methodReturnType);
        const bool interfaceNullable =
            signature.returnNullable || TypeConversionUtils::isNullableType(resolvedReturnType);
        if (implNullable && !interfaceNullable) {
            throw errors::TypeException(
                "Method '" + signature.name + "' in class '" + classDef->getName() +
                "' has return type '" + TypeConversionUtils::stripNullable(methodReturnType) +
                "?' but interface '" + required.displayName + "' requires the non-nullable '" +
                resolvedReturnType + "'" + suffix,
                location
            );
        }
    }

    void InterfaceRegistrar::validateParameters(
        const ClassDefPtr& classDef,
        const RequiredInterface& required,
        const runtimeTypes::klass::MethodSignature& signature,
        const ImplementingMethod& impl,
        const TypeParameterMatch& match,
        const std::string& suffix,
        const ast::SourceLocation& location
    ) const
    {
        // Instance methods carry 'this' as their first parameter; skip it.
        const auto& methodParams = impl.method->getParameters();
        size_t userParamCount = methodParams.size();
        size_t paramOffset = 0;
        if (!impl.method->isStatic() && !methodParams.empty()) {
            userParamCount--;
            paramOffset = 1;
        }

        if (userParamCount != signature.parameters.size()) {
            throw errors::TypeException(
                "Method '" + signature.name + "' in class '" + classDef->getName() +
                "' has " + std::to_string(userParamCount) + " parameters" +
                " but interface '" + required.displayName + "' requires " +
                std::to_string(signature.parameters.size()) + " parameters" + suffix,
                location
            );
        }

        const auto& methodUnifiedParams = impl.method->getUnifiedParameters();
        for (size_t i = 0; i < signature.parameters.size(); ++i) {
            // Unified parameter type if available (no 'this'), otherwise the basic ValueType
            const std::string methodParamText =
                (i < methodUnifiedParams.size() && methodUnifiedParams[i].second)
                    ? methodUnifiedParams[i].second->toString()
                    : ::types::TypeConversionUtils::getTypeDisplayName(methodParams[i + paramOffset].second);
            const std::string methodParamType = toClassScope(impl, methodParamText);

            const std::string interfaceParamText = signature.parameters[i].second->toString();
            const std::string resolvedParamType = interfaceTypeShown(interfaceParamText, match);

            // MYT-630: compared with the methods' own type parameters matched by position.
            if (!sameTypeApartFromNullability(implTypeCompared(impl, methodParamText, match),
                                              interfaceTypeCompared(interfaceParamText, match))) {
                throw errors::TypeException(
                    "Method '" + signature.name + "' parameter " + std::to_string(i + 1) +
                    " in class '" + classDef->getName() +
                    "' has type '" + methodParamType +
                    "' but interface '" + required.displayName + "' requires '" +
                    resolvedParamType + "'" + suffix,
                    location
                );
            }

            // MYT-596: the mirror of the return rule. A caller holding the
            // interface may pass null to a `T?` parameter, so the
            // implementation must accept it; accepting more (interface `T`,
            // implementation `T?`) is sound.
            using ::types::TypeConversionUtils;
            const bool interfaceNullable =
                signature.isParameterNullable(i) || TypeConversionUtils::isNullableType(resolvedParamType);
            const bool implNullable =
                impl.method->isParameterNullable(i) || TypeConversionUtils::isNullableType(methodParamType);
            if (interfaceNullable && !implNullable) {
                throw errors::TypeException(
                    "Method '" + signature.name + "' parameter " + std::to_string(i + 1) +
                    " in class '" + classDef->getName() +
                    "' has type '" + methodParamType +
                    "' but interface '" + required.displayName + "' requires the nullable '" +
                    TypeConversionUtils::stripNullable(resolvedParamType) + "?'" + suffix,
                    location
                );
            }
        }
    }

    std::string InterfaceRegistrar::toClassScope(const ImplementingMethod& impl, const std::string& typeName) const
    {
        // Own methods are already in the class's scope.
        return impl.classScope.empty() ? typeName : resolveGenericType(typeName, impl.classScope);
    }
}
