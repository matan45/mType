#include "ClassDefinition.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>
#include "OverrideSignature.hpp"
#include "SignatureUtils.hpp"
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
    }

    ClassDefinition::MethodLookupResult ClassDefinition::findInstanceMethodForCallNameCached(
        const std::string& callName,
        size_t argCount) const
    {
        if (!SignatureUtils::hasSignature(callName))
        {
            return findInstanceMethodCached(SignatureUtils::extractSimpleName(callName), argCount);
        }

        std::string ignoredClassName;
        std::string methodName;
        std::string typeSignature;
        if (!SignatureUtils::parseQualifiedName(callName, ignoredClassName, methodName, typeSignature))
        {
            SignatureUtils::parseFunctionName(callName, methodName, typeSignature);
        }

        const std::string cacheKey = "sig:" + methodName + "/" + typeSignature;
        auto cached = instanceMethodCache.find(cacheKey);
        if (cached != instanceMethodCache.end())
        {
            return cached->second;
        }
        auto result = findMethodForSignatures(methodName, callSignatureCandidates(methodName, typeSignature), argCount);
        instanceMethodCache[cacheKey] = result;
        return result;
    }

    std::vector<std::string> ClassDefinition::callSignatureCandidates(
        const std::string& methodName,
        const std::string& typeSignature) const
    {
        std::vector<std::string> candidates;
        const auto levels = ancestorTypeBindings();

        // MYT-732: a call of a generic method names that method's own type
        // parameters. An override may name them differently, so they are
        // compared by position.
        const std::string called = OverrideSignature::ignoringNullability(typeSignature);
        const auto addByPosition = [&](const ClassDefinition& owner, const OverrideSignature::Bindings& bindings) {
            for (const auto& method : owner.getAllInstanceMethodOverloads(methodName))
            {
                if (method && !method->getGenericTypeParameters().empty() &&
                    OverrideSignature::ignoringNullability(method->getTypeSignature()) == called)
                {
                    addUnique(candidates, OverrideSignature::of(*method, bindings));
                }
            }
        };
        addByPosition(*this, {});
        const auto ancestors = getInheritanceChain();
        for (size_t i = 0; i < ancestors.size() && i < levels.size(); ++i)
        {
            addByPosition(*ancestors[i], levels[i]);
        }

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
        const auto resultFor = [&](const std::shared_ptr<MethodDefinition>& method, const ClassDefinition& owner) {
            MethodLookupResult result;
            result.method = method;
            result.definingClassName = owner.getName();
            result.qualifiedName =
                vm::MethodSignature::fromMethodDefinition(method.get()).toMangledName(result.definingClassName, false);
            return result;
        };
        // MYT-732: every spelling of one class before the next class, so that
        // an override wins over a parent method spelled like the call.
        for (const auto& signature : signatures)
        {
            if (auto own = declaredOverload(*this, methodName, signature))
            {
                return resultFor(own, *this);
            }
            for (const auto& ancestor : ancestors)
            {
                if (auto inherited = declaredOverload(*ancestor, methodName, signature))
                {
                    return resultFor(inherited, *ancestor);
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
