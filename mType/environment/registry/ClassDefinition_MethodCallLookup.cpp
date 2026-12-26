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
#include "../../errors/RuntimeException.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../vm/MethodSignature.hpp"

// The method a compiled call runs. The call is named after the parameter types
// of the method the compiler saw ("take/Bag<T>"), which the receiver's class may
// override with the type parameters bound ("take/Bag<Apple>").
namespace runtimeTypes::klass
{
    namespace
    {
        constexpr const char* OBJECT = "Object";
        constexpr const char* EQUALS = "equals";
        constexpr const char* OBJECT_EQUALS = "Object::equals/Object";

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
                // Mid<U>'s private put(U) is no override of the put(Apple) that a Low extends Mid<Apple> inherits.
                if (overload.ancestor && !OverrideSignature::isInherited(*overload.method))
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

        // Whether calls that know their receiver as another class may find the method.
        bool isVisible(const SeenOverload& overload)
        {
            return OverrideSignature::isInherited(*overload.method);
        }

        size_t parameterCount(const MethodDefinition& method)
        {
            return method.getParameters().size() - (method.getParameters().empty() ? 0 : 1);  // `this`
        }

        // What answers for Object's equals when no class on the way down wrote
        // an equals(Object): the nearest equals(Point) that one wrote. Whoever
        // runs it checks the argument first (EqualsOverload).
        const SeenOverload* orWrittenEquals(const std::vector<SeenOverload>& overloads, const SeenOverload* found)
        {
            const auto isWritten = [](const SeenOverload& overload) {
                return !overload.method->isSynthetic() &&
                       !(overload.ancestor && overload.ancestor->getName() == OBJECT);
            };
            if (found && isWritten(*found))
            {
                return found;
            }
            for (const auto& overload : overloads)
            {
                if (&overload == found)
                {
                    break;
                }
                if (isWritten(overload) && isVisible(overload) && !overload.method->isAbstract() &&
                    parameterCount(*overload.method) == 1)
                {
                    return &overload;
                }
            }
            return found;
        }

        // The methods that a name without parameter types may mean. A private
        // one counts only when there is no other.
        std::vector<const SeenOverload*> namedOverloads(const std::vector<SeenOverload>& overloads, size_t argCount)
        {
            std::vector<const SeenOverload*> visible;
            std::vector<const SeenOverload*> hidden;
            for (const auto& overload : overloads)
            {
                if (parameterCount(*overload.method) != argCount) continue;
                auto& others = isVisible(overload) ? visible : hidden;
                const std::string plain = SignatureUtils::withoutNullability(overload.signature);
                const bool isOverridden = std::any_of(others.begin(), others.end(), [&](const SeenOverload* nearer) {
                    return SignatureUtils::withoutNullability(nearer->signature) == plain &&
                           (nearer->ancestor != overload.ancestor || nearer->signature == overload.signature);
                });
                if (!isOverridden) others.push_back(&overload);
            }
            return visible.empty() ? hidden : visible;
        }

        [[noreturn]] void refuseAmbiguousName(const std::string& className, const std::string& methodName,
                                              const std::vector<std::string>& signatures)
        {
            std::string names;
            for (const auto& signature : signatures)
            {
                names += (names.empty() ? "'" : ", '") + methodName + "/" + signature + "'";
            }
            throw errors::RuntimeException("Method name '" + methodName + "' is ambiguous: class '" + className +
                                           "' has " + names + ". Give the parameter types with the name");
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

        // The same for a call that names no class above the receiver's: an
        // interface, no class at all (a host's "put/Apple"), or Object, whose
        // methods a value class has without a parent.
        std::optional<std::string> seenElsewhere(const ClassDefinition& receiver, const CalledMethod& called,
                                                 const environment::Environment& environment)
        {
            if (called.declaringType.empty() || called.declaringType == OBJECT)
            {
                return called.signature;
            }
            return InterfaceCallSignature::seenBy(receiver, called, environment);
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
                                          : seenElsewhere(receiver, called, environment);
            const auto* found = seen ? findSeen(overloads, *seen) : nullptr;
            if (called.name == EQUALS && seen == OBJECT)
            {
                found = orWrittenEquals(overloads, found);
            }
            return found ? resultOf(receiver, *found) : ClassDefinition::MethodLookupResult{};
        }
    }

    const ClassDefinition::MethodLookupResult& ClassDefinition::findInstanceMethodCachedEntry(
        const std::string& methodName, size_t argCount) const
    {
        const std::string cacheKey = methodName + "/" + std::to_string(argCount);
        const auto cached = instanceMethodCache.find(cacheKey);
        if (cached != instanceMethodCache.end())
        {
            return cached->second;
        }
        const auto overloads = seenOverloads(*this, methodName);
        const auto named = namedOverloads(overloads, argCount);
        if (named.size() > 1)
        {
            std::vector<std::string> signatures;
            for (const auto* overload : named) signatures.push_back(overload->spelled);
            refuseAmbiguousName(getName(), methodName, signatures);
        }
        // A miss is cached too.
        return instanceMethodCache.emplace(cacheKey, named.empty() ? MethodLookupResult{} : resultOf(*this, *named.front()))
            .first->second;
    }

    std::shared_ptr<MethodDefinition> ClassDefinition::findStaticMethodForCallName(const std::string& callName) const
    {
        const std::string simpleName = SignatureUtils::extractSimpleName(callName.substr(0, callName.find('$')));
        for (const auto& method : getAllStaticMethodOverloads(simpleName))
        {
            if (vm::MethodSignature::fromMethodDefinition(method.get()).toMangledName(getName(), true) == callName)
            {
                return method;
            }
        }
        return nullptr;
    }

    std::shared_ptr<MethodDefinition> ClassDefinition::findStaticMethodNamed(const std::string& name,
                                                                              size_t argCount) const
    {
        const CalledMethod called(name);
        const auto signatureOf = [](const MethodDefinition& method) {
            return SignatureUtils::generateTypeSignatureFromNames(
                vm::MethodSignature::fromMethodDefinition(&method).getParameterTypes());
        };
        auto named = getAllStaticMethodOverloads(called.name);
        std::erase_if(named, [&](const auto& method) {
            return method->getParameters().size() != argCount ||
                   (!called.signature.empty() && !called.spells(signatureOf(*method)));
        });
        // As for instance methods, a private one counts only when there is no other.
        const auto isHidden = [](const auto& method) {
            return method->getAccessModifier() == ast::AccessModifier::PRIVATE;
        };
        if (!std::all_of(named.begin(), named.end(), isHidden))
        {
            std::erase_if(named, isHidden);
        }
        if (named.size() > 1)
        {
            std::vector<std::string> signatures;
            for (const auto& method : named) signatures.push_back(signatureOf(*method));
            refuseAmbiguousName(getName(), called.name, signatures);
        }
        return named.empty() ? nullptr : named.front();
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
            const std::string simpleName = SignatureUtils::extractSimpleName(callName);
            // Every object has Object's equals, so that is the one the name alone means.
            return argCount == 1 && simpleName == EQUALS
                       ? findInstanceMethodForCallNameCached(OBJECT_EQUALS, argCount, environment)
                       : findInstanceMethodCachedEntry(simpleName, argCount);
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
            result = findInstanceMethodCachedEntry(called.name, argCount);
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
