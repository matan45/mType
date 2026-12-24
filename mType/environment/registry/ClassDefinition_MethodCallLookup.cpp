#include "ClassDefinition.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>
#include "OverrideSignature.hpp"
#include "SignatureUtils.hpp"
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

        // "Shelf::take/Bag<Apple>" -> {"take", "Bag<Apple>"}.
        std::pair<std::string, std::string> nameAndSignature(const std::string& callName)
        {
            std::string className;
            std::string methodName;
            std::string typeSignature;
            if (!SignatureUtils::parseQualifiedName(callName, className, methodName, typeSignature))
            {
                SignatureUtils::parseFunctionName(callName, methodName, typeSignature);
            }
            return {methodName, typeSignature};
        }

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
                for (const auto& method : owner.getAllInstanceMethodOverloads(methodName))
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

        // The overload of the nearest class, or of the farthest, whose
        // `spelling` is `wanted`. A `?` does not count, unless the class has
        // two that differ in nothing else.
        const SeenOverload* findSpelled(const std::vector<SeenOverload>& overloads, std::string SeenOverload::*spelling,
                                        const std::string& wanted, bool farthest, bool abstractToo)
        {
            const std::string plain = SignatureUtils::withoutNullability(wanted);
            const SeenOverload* found = nullptr;
            for (const auto& overload : overloads)
            {
                if ((overload.method->isAbstract() && !abstractToo) ||
                    SignatureUtils::withoutNullability(overload.*spelling) != plain)
                {
                    continue;
                }
                const bool sameClass = found && found->owner == overload.owner;
                if (!found || (sameClass ? overload.*spelling == wanted : farthest))
                {
                    found = &overload;
                }
            }
            return found;
        }

        // The method that a call named "put/T" runs, or, with `forDeclaration`,
        // the one it is checked against, which may be abstract. The call names a
        // declaration, `put(T)` of Bag<T>, and each class on the way down may
        // spell its override in its own way: `put(V)` of Mid<V>, `put(Apple)`.
        // They are the same method when the receiver sees them so.
        ClassDefinition::MethodLookupResult findOverrideOfCalled(
            const ClassDefinition& receiver, const std::string& methodName, const std::string& typeSignature,
            bool forDeclaration)
        {
            const auto ancestors = receiver.getInheritanceChain();
            const auto overloads = seenOverloads(receiver, ancestors, methodName);
            // Two classes may use one letter for different types. The compiler
            // means the class nearest to the static type of the receiver. The
            // object may be of a subclass that uses the letter again, so a call
            // that runs goes by the farthest class.
            const auto* named = findSpelled(overloads, &SeenOverload::declared,
                                            ::types::TypeConversionUtils::canonicalTypeName(typeSignature),
                                            /*farthest=*/!forDeclaration, /*abstractToo=*/true);
            const auto* found = named ? findSpelled(overloads, &SeenOverload::seen, named->seen, /*farthest=*/false,
                                                    /*abstractToo=*/forDeclaration)
                                      : nullptr;
            return found ? lookupResult(found->method, *found->owner) : ClassDefinition::MethodLookupResult{};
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

        const auto [methodName, typeSignature] = nameAndSignature(callName);
        const std::string cacheKey = "sig:" + methodName + "/" + typeSignature;
        auto cached = instanceMethodCache.find(cacheKey);
        if (cached != instanceMethodCache.end())
        {
            return cached->second;
        }
        auto result = findOverrideOfCalled(*this, methodName, typeSignature, /*forDeclaration=*/false);
        if (!result.method)
        {
            // No class declares a method spelled so.
            result = findMethodForSignatures(methodName, callSignatureCandidates(methodName, typeSignature), argCount);
        }
        instanceMethodCache[cacheKey] = result;
        return result;
    }

    ClassDefinition::MethodLookupResult ClassDefinition::findDeclaredMethodForCallName(
        const std::string& callName,
        size_t argCount) const
    {
        if (SignatureUtils::hasSignature(callName))
        {
            const auto [methodName, typeSignature] = nameAndSignature(callName);
            if (auto declared = findOverrideOfCalled(*this, methodName, typeSignature, /*forDeclaration=*/true);
                declared.method)
            {
                return declared;
            }
        }
        return findInstanceMethodForCallNameCached(callName, argCount);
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
