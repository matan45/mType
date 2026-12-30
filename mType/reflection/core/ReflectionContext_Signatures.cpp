#include "ReflectionContext.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "MemberTypes.hpp"
#include "ReflectionErrors.hpp"

// MYT-550 / MYT-551: method and constructor lookups that answer exactly one
// member — by parameter types, or by arity when only one signature has it.
namespace reflection
{
    using Kind = ReflectionErrors::Kind;
    using runtimeTypes::klass::MethodDefinition;

    namespace
    {
        bool isPublic(ast::AccessModifier modifier)
        {
            return modifier == ast::AccessModifier::PUBLIC;
        }

        size_t userArity(const MethodDefinition& method)
        {
            const size_t count = method.getParameters().size();
            return (!method.isStatic() && count > 0) ? count - 1 : count;
        }

        // "show(int, Label)" from declared types.
        std::string signatureOf(const std::string& name, const std::vector<MemberTypes::TypePtr>& types)
        {
            std::string text = name + "(";
            for (size_t i = 0; i < types.size(); ++i)
            {
                text += (i > 0 ? ", " : "") + MemberTypes::nameOf(types[i]);
            }
            return text + ")";
        }

        std::string joinHandles(std::span<const int64_t> types)
        {
            std::string key = "(";
            for (size_t i = 0; i < types.size(); ++i)
            {
                key += (i > 0 ? "," : "") + std::to_string(types[i]);
            }
            return key + ")";
        }

        // "Use getMethod(name, Class[]) to pick one." / "getDeclaredConstructor(Class[])".
        std::string scopeHint(const char* member, const char* parameters, bool declaredOnly)
        {
            return std::string("Use ") + (declaredOnly ? "getDeclared" : "get") + member + "(" + parameters +
                   ") to pick one.";
        }
    }

    std::vector<ReflectionContext::MethodCandidate> ReflectionContext::methodCandidates(
        const std::shared_ptr<environment::Environment>& env, int64_t classHandle, const std::string& name,
        std::optional<size_t> arity, bool declaredOnly)
    {
        std::vector<MethodCandidate> out;
        if (auto classDef = classForLookup(classHandle))
        {
            for (const auto& hit : MemberLookup::methodsNamed(classDef, name, arity, declaredOnly))
            {
                const int64_t open = getOrCreateClassHandle(hit.owner);
                const int64_t view = memberView(env, classHandle, open, hit.definition->isStatic());
                out.push_back(MethodCandidate{view, open, hit.definition});
            }
            return out;
        }
        // MYT-544: an interface's methods (all public, abstract).
        if (const int64_t open = openInterfaceHandle(classHandle))
        {
            for (const auto& [declaring, method] : interfaceMethodHits(env, open, declaredOnly))
            {
                if (method->getName() == name && (!arity || userArity(*method) == *arity))
                {
                    const int64_t view = memberView(env, classHandle, declaring, method->isStatic());
                    out.push_back(MethodCandidate{view, declaring, method});
                }
            }
        }
        return out;
    }

    int64_t ReflectionContext::selectMethod(const std::shared_ptr<environment::Environment>& env,
                                            std::vector<MethodCandidate> candidates, const std::string& name,
                                            const std::string& what, bool declaredOnly)
    {
        const bool anyMatched = !candidates.empty();
        if (!declaredOnly)
        {
            std::erase_if(candidates, [](const MethodCandidate& c) { return !isPublic(c.method->getAccessModifier()); });
            if (candidates.empty() && anyMatched)
            {
                ReflectionErrors::raise(env, Kind::NoSuchMethod,
                                        "Method " + name + " is not public. Use getDeclaredMethod() instead.");
            }
        }
        if (candidates.empty())
        {
            ReflectionErrors::raise(env, Kind::NoSuchMethod, "Method not found: " + what);
        }
        if (candidates.size() > 1)
        {
            std::string list;
            for (const auto& c : candidates)
            {
                list += (list.empty() ? "" : ", ") + signatureOf(name, MemberTypes::parameterTypes(*c.method));
            }
            ReflectionErrors::raise(env, Kind::IllegalArgument, "Method " + what + " is ambiguous: " + list + ". " +
                                    scopeHint("Method", "name, Class[]", declaredOnly));
        }
        const MethodCandidate& chosen = candidates.front();
        return internMethodOf(chosen.declaring, chosen.open, chosen.method, name);
    }

    int64_t ReflectionContext::selectConstructor(const std::shared_ptr<environment::Environment>& env,
                                                 int64_t classHandle, std::vector<ConstructorHit> candidates,
                                                 const std::string& what, bool declaredOnly)
    {
        const bool anyMatched = !candidates.empty();
        if (!declaredOnly)
        {
            std::erase_if(candidates, [](const ConstructorHit& c) { return !isPublic(c.definition->getAccessModifier()); });
            if (candidates.empty() && anyMatched)
            {
                ReflectionErrors::raise(env, Kind::NoSuchMethod,
                                        "Constructor is not public. Use getDeclaredConstructor() instead.");
            }
        }
        if (candidates.empty())
        {
            ReflectionErrors::raise(env, Kind::NoSuchMethod, what);
        }
        if (candidates.size() > 1)
        {
            const std::string className = canonicalClassName(classHandle);
            std::string list;
            for (const auto& c : candidates)
            {
                list += (list.empty() ? "" : ", ") + signatureOf(className, MemberTypes::parameterTypes(*c.definition));
            }
            ReflectionErrors::raise(env, Kind::IllegalArgument, "Constructor of " + className + " is ambiguous: " +
                                    list + ". " + scopeHint("Constructor", "Class[]", declaredOnly));
        }
        return internConstructor(candidates.front(), classHandle);
    }

    bool ReflectionContext::parametersMatch(const std::shared_ptr<environment::Environment>& env,
                                            const TypeScope& scope, const std::vector<::types::UnifiedTypePtr>& declared,
                                            std::span<const int64_t> types, bool exact, int64_t viewHandle)
    {
        if (declared.size() != types.size()) return false;
        // MYT-558: the arguments of the member's own declaring view (an
        // inherited member is matched with its declarer's, not the queried
        // class's). The exact tier never substitutes: Sub.f(Int) and an
        // inherited Base<Int>.f(T) must not both match Int exactly.
        std::unordered_map<std::string, ::types::UnifiedTypePtr> substitution;
        if (!exact) substitution = typeArgumentsOf(viewHandle);
        TypeScope viewScope = scope;
        viewScope.arguments = &substitution;
        for (size_t i = 0; i < declared.size(); ++i)
        {
            if (exact)
            {
                if (MemberTypes::handleOf(*this, declared[i], env, scope) != types[i]) return false;
                continue;
            }
            if (MemberTypes::erasedHandleOf(*this, declared[i], env, scope) == types[i]) continue;
            auto bound = MemberTypes::argumentOf(declared[i], viewScope);
            if (!bound || TypeMirrorFactory::handleFor(*this, bound, env) != types[i])
            {
                return false;
            }
        }
        return true;
    }

    int64_t ReflectionContext::methodMirrorBySignature(const std::shared_ptr<environment::Environment>& env,
                                                       int64_t classHandle, const std::string& name,
                                                       std::span<const int64_t> parameterTypes, bool declaredOnly)
    {
        classForLookup(classHandle);  // the defined error for an invalid handle
        const std::string key = name + joinHandles(parameterTypes);
        const int64_t cached = members.cachedMethod(classHandle, key, parameterTypes.size(), declaredOnly);
        if (cached != -1) return cached;
        const auto candidates = methodCandidates(env, classHandle, name, parameterTypes.size(), declaredOnly);
        std::vector<MethodCandidate> matches;
        for (const bool exact : {true, false})
        {
            for (const auto& c : candidates)
            {
                TypeScope scope;
                scope.ownerHandle = c.open;
                scope.method = c.method.get();
                scope.methodHandle = internMethodOf(c.open, c.open, c.method, name);
                if (parametersMatch(env, scope, MemberTypes::parameterTypes(*c.method), parameterTypes, exact,
                                    c.declaring))
                {
                    matches.push_back(c);
                }
            }
            if (!matches.empty()) break;
        }
        std::vector<std::string> names;
        for (int64_t type : parameterTypes) names.push_back(canonicalClassName(type));
        std::string what = name + "(";
        for (size_t i = 0; i < names.size(); ++i) what += (i > 0 ? ", " : "") + names[i];
        const int64_t id = selectMethod(env, std::move(matches), name, what + ")", declaredOnly);
        members.cacheMethod(classHandle, key, parameterTypes.size(), declaredOnly, id);
        return id;
    }

    int64_t ReflectionContext::constructorMirrorBySignature(const std::shared_ptr<environment::Environment>& env,
                                                            int64_t classHandle,
                                                            std::span<const int64_t> parameterTypes,
                                                            bool declaredOnly)
    {
        auto classDef = classForLookup(classHandle);
        std::string what = canonicalClassName(classHandle) + "(";
        for (size_t i = 0; i < parameterTypes.size(); ++i)
        {
            what += (i > 0 ? ", " : "") + canonicalClassName(parameterTypes[i]);
        }
        what = "Constructor not found: " + what + ")";
        if (!classDef) ReflectionErrors::raise(env, Kind::NoSuchMethod, what);
        const std::string key = joinHandles(parameterTypes);
        const int64_t cached = members.cachedConstructor(classHandle, key, parameterTypes.size(), declaredOnly);
        if (cached != -1) return cached;
        TypeScope scope;
        scope.ownerHandle = getOrCreateClassHandle(classDef);
        std::vector<ConstructorHit> matches;
        for (const bool exact : {true, false})
        {
            for (const auto& hit : MemberLookup::constructors(classDef, true))
            {
                if (parametersMatch(env, scope, MemberTypes::parameterTypes(*hit.definition), parameterTypes, exact,
                                    classHandle))
                {
                    matches.push_back(hit);
                }
            }
            if (!matches.empty()) break;
        }
        const int64_t id = selectConstructor(env, classHandle, std::move(matches), what, declaredOnly);
        members.cacheConstructor(classHandle, key, parameterTypes.size(), declaredOnly, id);
        return id;
    }
}
