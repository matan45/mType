#include "ClassDefinition.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include "InterfaceCallSignature.hpp"
#include "OverrideSignature.hpp"
#include "SignatureUtils.hpp"
#include "../Environment.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeSubstitutionService.hpp"
#include "../../vm/MethodSignature.hpp"

// The method a compiled call runs. The call is named after the parameter types
// of the method the compiler saw ("take/Bag<T>"), which the receiver's class may
// override with the type parameters bound ("take/Bag<Apple>").
namespace runtimeTypes::klass
{
    namespace
    {
        void addUnique(std::vector<std::string>& signatures, const std::string& signature)
        {
            if (std::find(signatures.begin(), signatures.end(), signature) == signatures.end())
            {
                signatures.push_back(signature);
            }
        }

        // The method `classDef` itself declares for `signature`: the exact
        // spelling, else one that differs in `?` and spaces only. A call name
        // carries no outer `?` (MYT-499), and an override may leave out a
        // nested one: `take(Bag<Apple?>)` over `take(Bag<Apple>)` (MYT-732).
        std::shared_ptr<MethodDefinition> declaredOverload(
            const ClassDefinition& classDef, const std::string& methodName, const std::string& signature)
        {
            auto exact = classDef.findInstanceMethodByTypeSignature(methodName, signature);
            if (exact && !exact->isAbstract())
            {
                return exact;
            }
            const std::string wanted = OverrideSignature::ignoringNullability(signature);
            for (const auto& method : classDef.getAllInstanceMethodOverloads(methodName))
            {
                if (method && !method->isAbstract() &&
                    OverrideSignature::ignoringNullability(OverrideSignature::of(*method)) == wanted)
                {
                    return method;
                }
            }
            return nullptr;
        }

        size_t concreteOverloadsOfArity(const ClassDefinition& classDef, const std::string& methodName, size_t argCount)
        {
            const auto overloads = classDef.getAllInstanceMethodOverloads(methodName);
            return static_cast<size_t>(std::count_if(overloads.begin(), overloads.end(), [&](const auto& method) {
                if (!method || method->isAbstract()) return false;
                size_t arity = method->getParameters().size();
                if (!method->isStatic() && arity > 0) --arity;  // `this`
                return arity == argCount;
            }));
        }

        // "Shelf::take/Bag<Apple>": {"Shelf", "take", "Bag<Apple>"}.
        struct CalledMethod
        {
            std::string declaringType;  // empty for a name without one
            std::string name;
            std::string signature;

            explicit CalledMethod(const std::string& callName)
            {
                if (!SignatureUtils::parseQualifiedName(callName, declaringType, name, signature))
                {
                    declaringType.clear();
                    SignatureUtils::parseFunctionName(callName, name, signature);
                }
                signature = ::types::TypeConversionUtils::canonicalTypeName(signature);
            }
        };

        ClassDefinition::MethodLookupResult lookupResult(
            const std::shared_ptr<MethodDefinition>& method, const ClassDefinition& owner)
        {
            ClassDefinition::MethodLookupResult result;
            result.method = method;
            result.definingClassName = owner.getName();
            result.qualifiedName =
                vm::MethodSignature::fromMethodDefinition(method.get()).toMangledName(result.definingClassName, false);
            return result;
        }

        // A method of one class of the receiver's hierarchy.
        struct SeenOverload
        {
            std::shared_ptr<MethodDefinition> method;
            const ClassDefinition* owner;
            std::string declared;  // "T", as its class spells it
            std::string seen;      // "Apple", with the type parameters bound as the receiver has them
        };

        // Of the receiver's class and its ancestors, nearest class first.
        std::vector<SeenOverload> seenOverloads(
            const ClassDefinition& receiver, const std::vector<std::shared_ptr<ClassDefinition>>& ancestors,
            const std::string& methodName)
        {
            using ::types::TypeConversionUtils;
            std::vector<SeenOverload> overloads;
            const auto collect = [&](const ClassDefinition& owner, const OverrideSignature::Bindings& bindings) {
                auto methods = owner.getAllInstanceMethodOverloads(methodName);
                // MYT-274: a synthesized equals / hashCode stands beside the declared ones.
                const auto synthetic = owner.getSyntheticInstanceMethodOverloads(methodName);
                methods.insert(methods.end(), synthetic.begin(), synthetic.end());
                for (const auto& method : methods)
                {
                    if (!method) continue;
                    // The method's own type parameters go by position (MYT-732)
                    // and hide a class parameter of the same name.
                    OverrideSignature::Bindings all = OverrideSignature::positions(*method);
                    all.insert(bindings.begin(), bindings.end());
                    const std::string declared = method->getTypeSignature();
                    overloads.push_back({method, &owner, TypeConversionUtils::canonicalTypeName(declared),
                                         TypeConversionUtils::canonicalTypeName(OverrideSignature::bind(declared, all))});
                }
            };
            collect(receiver, {});
            const auto levels = receiver.ancestorTypeBindings();
            for (size_t i = 0; i < ancestors.size() && i < levels.size(); ++i)
            {
                collect(*ancestors[i], levels[i]);
            }
            return overloads;
        }

        // The nearest overload that the receiver sees with the types `wanted`. A
        // `?` does not count, unless the class has two that differ in nothing else.
        const SeenOverload* findSeen(const std::vector<SeenOverload>& overloads, const std::string& wanted)
        {
            const std::string plain = SignatureUtils::withoutNullability(wanted);
            const SeenOverload* found = nullptr;
            for (const auto& overload : overloads)
            {
                if (overload.method->isAbstract() || SignatureUtils::withoutNullability(overload.seen) != plain)
                {
                    continue;
                }
                if (!found || (found->owner == overload.owner && overload.seen == wanted))
                {
                    found = &overload;
                }
            }
            return found;
        }

        // The declaration a call is named after: the method of the class it
        // names, with the types it names.
        const SeenOverload* findDeclaration(const std::vector<SeenOverload>& overloads, const CalledMethod& called)
        {
            const std::string plain = SignatureUtils::withoutNullability(called.signature);
            const SeenOverload* found = nullptr;
            for (const auto& overload : overloads)
            {
                if (overload.owner->getName() == called.declaringType &&
                    SignatureUtils::withoutNullability(overload.declared) == plain &&
                    (!found || overload.declared == called.signature))
                {
                    found = &overload;
                }
            }
            return found;
        }

        // The call names a declaration, `put(T)` of Bag<T>, and each class on
        // the way down may spell its override in its own way: `put(V)` of
        // Mid<V>, `put(Apple)`. They are the same method when the receiver
        // sees them so. A class may use the letter T for a type of its own:
        // the class in the name tells its put(T) from the one of Bag.
        ClassDefinition::MethodLookupResult findOverrideOfCalled(
            const ClassDefinition& receiver, const CalledMethod& called, const environment::Environment& environment)
        {
            const auto ancestors = receiver.getInheritanceChain();
            const auto overloads = seenOverloads(receiver, ancestors, called.name);
            const auto* declaration = findDeclaration(overloads, called);
            // A private method is not inherited, so nothing overrides it.
            if (declaration && !OverrideSignature::isInherited(*declaration->method))
            {
                return lookupResult(declaration->method, *declaration->owner);
            }
            const auto seen = declaration
                ? std::optional<std::string>(declaration->seen)
                : InterfaceCallSignature::seenBy(receiver, called.declaringType, called.name, called.signature,
                                                 environment);
            const auto* found = seen ? findSeen(overloads, *seen) : nullptr;
            return found ? lookupResult(found->method, *found->owner) : ClassDefinition::MethodLookupResult{};
        }
    }

    const ClassDefinition::MethodLookupResult& ClassDefinition::findInstanceMethodForCallNameCached(
        const std::string& callName,
        size_t argCount,
        const environment::Environment& environment) const
    {
        const bool namesDeclaration = SignatureUtils::hasSignature(callName) ||
                                      (argCount == 0 && callName.find("::") != std::string::npos);
        if (!namesDeclaration)
        {
            return findInstanceMethodCachedEntry(SignatureUtils::extractSimpleName(callName), argCount);
        }
        auto cached = instanceMethodCache.find(callName);
        if (cached != instanceMethodCache.end())
        {
            return cached->second;
        }
        const CalledMethod called(callName);
        auto result = findOverrideOfCalled(*this, called, environment);
        if (!result.method && !called.signature.empty())
        {
            // The declaring type is not one of this class: by the spelling.
            result = findMethodForSignatures(called.name, callSignatureCandidates(called.name, called.signature),
                                             argCount);
        }
        if (!result.method && (called.signature.empty() || environment.findInterface(called.declaringType)))
        {
            result = findInstanceMethodCached(called.name, argCount);
        }
        return instanceMethodCache.emplace(callName, std::move(result)).first->second;
    }

    ClassDefinition::MethodLookupResult ClassDefinition::findDeclaredMethodForCallName(
        const std::string& callName,
        size_t argCount,
        const environment::Environment& environment) const
    {
        if (callName.find("::") != std::string::npos)
        {
            const auto ancestors = getInheritanceChain();
            const CalledMethod called(callName);
            const auto overloads = seenOverloads(*this, ancestors, called.name);
            if (const auto* declaration = findDeclaration(overloads, called))
            {
                return lookupResult(declaration->method, *declaration->owner);
            }
        }
        return findInstanceMethodForCallNameCached(callName, argCount, environment);
    }

    std::vector<std::string> ClassDefinition::callSignatureCandidates(
        const std::string& methodName,
        const std::string& typeSignature) const
    {
        std::vector<std::string> candidates;
        const auto levels = ancestorTypeBindings();
        const std::string called = OverrideSignature::ignoringNullability(typeSignature);

        OverrideSignature::Bindings substitutions = parentTypeSubstitutionMap;
        for (const auto& [parameter, type] : ::types::TypeSubstitutionService().composeChain(inheritanceSubstitutionChain))
        {
            if (type) substitutions[parameter] = type->toString();
        }
        const auto addBound = [&](const OverrideSignature::Bindings& bindings) {
            // Binding drops spaces, which must not make an unbound signature
            // look like another spelling.
            const std::string bound = OverrideSignature::bind(typeSignature, bindings);
            if (OverrideSignature::ignoringNullability(bound) != called) addUnique(candidates, bound);
        };
        addBound(substitutions);
        // MYT-499: the call names the type parameters of the class that
        // declares the method, which may be any ancestor. With the direct
        // parent's only, an override two levels below `f(T)` never ran.
        std::for_each(levels.begin(), levels.end(), addBound);

        addUnique(candidates, typeSignature);
        return candidates;
    }

    ClassDefinition::MethodLookupResult ClassDefinition::findMethodForSignatures(
        const std::string& methodName,
        const std::vector<std::string>& signatures,
        size_t argCount) const
    {
        const auto ancestors = getInheritanceChain();
        for (const auto& signature : signatures)
        {
            if (auto own = declaredOverload(*this, methodName, signature))
            {
                return lookupResult(own, *this);
            }
            for (const auto& ancestor : ancestors)
            {
                if (auto inherited = declaredOverload(*ancestor, methodName, signature))
                {
                    return lookupResult(inherited, *ancestor);
                }
            }
        }

        size_t arityMatches = concreteOverloadsOfArity(*this, methodName, argCount);
        for (const auto& ancestor : ancestors)
        {
            arityMatches += concreteOverloadsOfArity(*ancestor, methodName, argCount);
        }
        if (arityMatches == 1)
        {
            auto only = findInstanceMethodCached(methodName, argCount);
            if (only.method && !only.method->isAbstract())
            {
                return only;
            }
        }
        return {};
    }
}
