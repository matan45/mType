#include "ClassDefinition.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include "CalledMethod.hpp"
#include "InterfaceCallSignature.hpp"
#include "OverrideSignature.hpp"
#include "SignatureUtils.hpp"
#include "../Environment.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../vm/MethodSignature.hpp"

// The method a compiled call runs. The call is named after the parameter types
// of the method the compiler saw ("take/Bag<T>"), which the receiver's class may
// override with the type parameters bound ("take/Bag<Apple>").
namespace runtimeTypes::klass
{
    namespace
    {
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

        // A method of a class or of one above it, as that class sees it.
        struct SeenOverload
        {
            std::shared_ptr<MethodDefinition> method;
            std::shared_ptr<const ClassDefinition> ancestor;  // null for a method of the class itself
            std::string spelled;    // "Apple,U": the type parameters of its class bound
            std::string signature;  // "Apple,#0": the method's own ones by position too (MYT-732)
        };

        // The nearest class first.
        std::vector<SeenOverload> seenOverloads(const ClassDefinition& viewer, const std::string& methodName)
        {
            std::vector<SeenOverload> overloads;
            const auto collect = [&](const ClassDefinition& owner,
                                     const std::shared_ptr<const ClassDefinition>& ancestor,
                                     const OverrideSignature::Bindings& bindings) {
                auto methods = owner.getAllInstanceMethodOverloads(methodName);
                // MYT-274: a synthesized equals / hashCode stands beside the declared ones.
                const auto synthetic = owner.getSyntheticInstanceMethodOverloads(methodName);
                methods.insert(methods.end(), synthetic.begin(), synthetic.end());
                for (const auto& method : methods)
                {
                    if (!method) continue;
                    // Its own type parameters hide a class parameter of the same name.
                    OverrideSignature::Bindings all = OverrideSignature::positions(*method);
                    OverrideSignature::Bindings ofClass = bindings;
                    std::erase_if(ofClass, [&all](const auto& binding) { return all.contains(binding.first); });
                    all.insert(ofClass.begin(), ofClass.end());
                    const auto boundBy = [&](const OverrideSignature::Bindings& types) {
                        return ::types::TypeConversionUtils::canonicalTypeName(
                            OverrideSignature::bind(method->getTypeSignature(), types));
                    };
                    overloads.push_back({method, ancestor, boundBy(ofClass), boundBy(all)});
                }
            };
            collect(viewer, nullptr, {});
            const auto ancestors = viewer.getInheritanceChain();
            const auto levels = viewer.ancestorTypeBindings();
            for (size_t i = 0; i < ancestors.size() && i < levels.size(); ++i)
            {
                collect(*ancestors[i], ancestors[i], levels[i]);
            }
            return overloads;
        }

        const SeenOverload* findSeen(const std::vector<SeenOverload>& overloads, const std::string& wanted)
        {
            const std::string plain = SignatureUtils::withoutNullability(wanted);
            const SeenOverload* found = nullptr;
            for (const auto& overload : overloads)
            {
                if (overload.method->isAbstract() || SignatureUtils::withoutNullability(overload.signature) != plain)
                {
                    continue;
                }
                // A nested `?` does not count, unless the class has two that differ in nothing else.
                if (!found || (found->ancestor == overload.ancestor && overload.signature == wanted))
                {
                    found = &overload;
                }
            }
            return found;
        }

        // The method that `called` means in the class it names: its own one, or
        // an inherited one, as a library may have moved it to a parent class
        // since the call was compiled.
        std::shared_ptr<MethodDefinition> declarationIn(const ClassDefinition& named, const CalledMethod& called,
                                                        const environment::Environment& environment)
        {
            const auto overloads = seenOverloads(named, called.name);
            const auto nearest = [&](const auto& matches) {
                const SeenOverload* found = nullptr;
                for (const auto& overload : overloads)
                {
                    if (overload.ancestor && !OverrideSignature::isInherited(*overload.method)) continue;
                    if (matches(overload) && (!found || (found->ancestor == overload.ancestor &&
                                                         overload.spelled == called.signature)))
                    {
                        found = &overload;
                    }
                }
                return found;
            };
            const auto* found = nearest([&](const SeenOverload& overload) { return called.spells(overload.spelled); });
            if (!found)
            {
                found = nearest([&](const SeenOverload& overload) {
                    auto typeParameters = named.getGenericParameters();
                    const auto& own = overload.method->getGenericTypeParameters();
                    typeParameters.insert(typeParameters.end(), own.begin(), own.end());
                    return called.renames(overload.spelled, typeParameters, environment);
                });
            }
            return found ? found->method : nullptr;
        }

        // The same as the receiver's class sees it; null when that is no
        // subclass of the class named.
        const SeenOverload* findDeclaration(const ClassDefinition& receiver, const std::vector<SeenOverload>& overloads,
                                            const CalledMethod& called, const environment::Environment& environment)
        {
            std::shared_ptr<MethodDefinition> declaration;
            if (receiver.getName() == called.declaringType)
            {
                declaration = declarationIn(receiver, called, environment);
            }
            else
            {
                const auto ancestors = receiver.getInheritanceChain();
                const auto named = std::find_if(ancestors.begin(), ancestors.end(), [&](const auto& ancestor) {
                    return ancestor->getName() == called.declaringType;
                });
                if (named != ancestors.end()) declaration = declarationIn(**named, called, environment);
            }
            const auto found = std::find_if(overloads.begin(), overloads.end(), [&](const SeenOverload& overload) {
                return declaration && overload.method == declaration;
            });
            return found == overloads.end() ? nullptr : &*found;
        }

        ClassDefinition::MethodLookupResult resultOf(const ClassDefinition& receiver, const SeenOverload& overload)
        {
            return lookupResult(overload.method, overload.ancestor ? *overload.ancestor : receiver);
        }

        // The call names a declaration, `put(T)` of Bag<T>, and each class on
        // the way down may spell its override in its own way: `put(V)` of
        // Mid<V>, `put(Apple)`. They are the same method when the receiver
        // sees them so. A class may use the letter T for a type of its own:
        // the class in the name tells its put(T) from the one of Bag.
        ClassDefinition::MethodLookupResult findOverrideOfCalled(
            const ClassDefinition& receiver, const CalledMethod& called, const environment::Environment& environment)
        {
            const auto overloads = seenOverloads(receiver, called.name);
            const auto* declaration = findDeclaration(receiver, overloads, called, environment);
            // A private method is not inherited, so nothing overrides it.
            if (declaration && !OverrideSignature::isInherited(*declaration->method))
            {
                return resultOf(receiver, *declaration);
            }
            const auto seen = declaration ? std::optional<std::string>(declaration->signature)
                                          : InterfaceCallSignature::seenBy(receiver, called, environment);
            const auto* found = seen ? findSeen(overloads, *seen) : nullptr;
            return found ? resultOf(receiver, *found) : ClassDefinition::MethodLookupResult{};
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
        if (!result.method && called.signature.empty())
        {
            // Without parameters the name says all. A value class has Object's
            // methods, and no parent that they are declared in.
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
            const CalledMethod called(callName);
            const auto overloads = seenOverloads(*this, called.name);
            if (const auto* declaration = findDeclaration(*this, overloads, called, environment))
            {
                return resultOf(*this, *declaration);
            }
        }
        return findInstanceMethodForCallNameCached(callName, argCount, environment);
    }
}
