#include "ClassDefinition.hpp"
#include <algorithm>
#include <set>
#include "OverrideSignature.hpp"
#include "SignatureUtils.hpp"
#include "../../types/TypeSubstitutionService.hpp"
#include "../../vm/MethodSignature.hpp"

namespace runtimeTypes::klass
{
    bool ClassDefinition::isSubclassOf(const std::string& className) const
    {
        if (parentClassName == className) {
            return true;
        }

        auto current = parentClass.lock();
        size_t depth = 0;

        while (current && depth < MAX_INHERITANCE_DEPTH) {
            if (current->getName() == className) {
                return true;
            }
            current = current->parentClass.lock();
            depth++;
        }

        return false;
    }

    bool ClassDefinition::isInheritanceTooDeep() const
    {
        size_t ancestors = 0;
        for (auto current = parentClass.lock(); current; current = current->parentClass.lock()) {
            if (++ancestors > MAX_INHERITANCE_DEPTH) return true;
        }
        return false;
    }

    bool ClassDefinition::hasUnresolvedAncestor() const
    {
        if (!hasParentClass()) {
            return false;
        }

        auto current = parentClass.lock();
        size_t depth = 0;

        while (current && depth < MAX_INHERITANCE_DEPTH) {
            if (!current->hasParentClass()) {
                return false;
            }
            current = current->parentClass.lock();
            depth++;
        }

        return !current;
    }

    std::shared_ptr<MethodDefinition> ClassDefinition::findMethodInHierarchy(const std::string& methodName, size_t argCount) const
    {
        auto method = findMethod(methodName, argCount);
        if (method) {
            return method;
        }

        return traverseHierarchyForMethod([&](const ClassDefinition* classDef) {
            return classDef->findMethod(methodName, argCount);
        });
    }

    std::shared_ptr<MethodDefinition> ClassDefinition::findInstanceMethodInHierarchy(const std::string& methodName, size_t argCount) const
    {
        auto method = findInstanceMethod(methodName, argCount);
        if (method) {
            return method;
        }

        return traverseHierarchyForMethod([&](const ClassDefinition* classDef) {
            return classDef->findInstanceMethod(methodName, argCount);
        });
    }

    std::shared_ptr<MethodDefinition> ClassDefinition::findStaticMethodInHierarchy(const std::string& methodName, size_t argCount) const
    {
        auto method = findStaticMethod(methodName, argCount);
        if (method) {
            return method;
        }

        return traverseHierarchyForMethod([&](const ClassDefinition* classDef) {
            return classDef->findStaticMethod(methodName, argCount);
        });
    }

    std::vector<std::shared_ptr<ClassDefinition>> ClassDefinition::getInheritanceChain() const
    {
        std::vector<std::shared_ptr<ClassDefinition>> chain;

        auto current = parentClass.lock();
        size_t depth = 0;

        while (current && depth < MAX_INHERITANCE_DEPTH) {
            chain.push_back(current);
            current = current->parentClass.lock();
            depth++;
        }

        return chain;
    }

    std::vector<std::unordered_map<std::string, std::string>> ClassDefinition::ancestorTypeBindings() const
    {
        const ::types::TypeSubstitutionService substitution;
        std::vector<std::unordered_map<std::string, std::string>> levels;
        std::shared_ptr<ClassDefinition> child;
        for (auto parent = parentClass.lock();
             parent && levels.size() < MAX_INHERITANCE_DEPTH; parent = parent->parentClass.lock())
        {
            auto bindings = child ? child->parentTypeSubstitutionMap : parentTypeSubstitutionMap;
            if (!levels.empty())
            {
                for (auto& [parameter, argument] : bindings)
                {
                    argument = substitution.resolveGenericType(argument, levels.back());
                }
            }
            levels.push_back(std::move(bindings));
            child = parent;
        }
        return levels;
    }

    std::vector<std::shared_ptr<MethodDefinition>> ClassDefinition::getAllInstanceMethodOverloadsInHierarchy(const std::string& methodName) const
    {
        std::vector<std::shared_ptr<MethodDefinition>> allOverloads;
        std::set<std::string> seenSignatures;

        // Signature key skips 'this' for instance methods so a derived override
        // dedups against the base's signature on lookup collision.
        auto getSignature = [](const std::shared_ptr<MethodDefinition>& method) {
            std::string sig = method->getName() + "(";
            const auto& params = method->getParametersWithTypes();
            size_t startIdx = (!method->isStatic() && !params.empty() && params[0].first == "this") ? 1 : 0;
            for (size_t i = startIdx; i < params.size(); ++i) {
                if (i > startIdx) sig += ",";
                sig += params[i].second.toString();
            }
            sig += ")";
            return sig;
        };

        auto localOverloads = getAllInstanceMethodOverloads(methodName);
        for (const auto& overload : localOverloads) {
            std::string sig = getSignature(overload);
            if (seenSignatures.insert(sig).second) {
                allOverloads.push_back(overload);
            }
        }

        // MYT-499: `take(T[])` of a `Tray<T>` is overridden by `take(Apple[])` of
        // a `Tray<Apple>` subclass. Its declared signature differs, so it used
        // to stay a candidate and made `a.take(xs)` ambiguous. The same holds
        // for a nested `?` and a renamed method type parameter (MYT-732).
        const auto levels = ancestorTypeBindings();
        size_t level = 0;
        std::set<std::string> overridden;  // signatures declared below `parent`
        for (const auto& overload : localOverloads) {
            overridden.insert(OverrideSignature::ignoringNullability(OverrideSignature::of(*overload)));
        }

        // MYT-750: not inherited. Offered only when there is no other, so that
        // the call is refused for the access.
        std::vector<std::shared_ptr<MethodDefinition>> hidden;
        auto parent = getParentClass();
        while (parent) {
            const OverrideSignature::Bindings bindings =
                level < levels.size() ? levels[level] : OverrideSignature::Bindings{};
            ++level;
            std::vector<std::string> declaredHere;
            for (const auto& overload : parent->getAllInstanceMethodOverloads(methodName)) {
                if (!OverrideSignature::isInherited(*overload)) {
                    hidden.push_back(overload);
                    continue;
                }
                const std::string bound =
                    OverrideSignature::ignoringNullability(OverrideSignature::of(*overload, bindings));
                declaredHere.push_back(bound);
                if (overridden.count(bound) == 0) {
                    allOverloads.push_back(overload);
                }
            }
            overridden.insert(declaredHere.begin(), declaredHere.end());
            parent = parent->getParentClass();
        }

        return allOverloads.empty() ? hidden : allOverloads;
    }

    std::vector<std::shared_ptr<MethodDefinition>> ClassDefinition::getAllStaticMethodOverloadsInHierarchy(const std::string& methodName) const
    {
        std::vector<std::shared_ptr<MethodDefinition>> allOverloads;
        std::set<std::string> seenSignatures;

        auto getSignature = [](const std::shared_ptr<MethodDefinition>& method) {
            std::string sig = method->getName() + "(";
            const auto& params = method->getParametersWithTypes();
            size_t startIdx = (!method->isStatic() && !params.empty() && params[0].first == "this") ? 1 : 0;
            for (size_t i = startIdx; i < params.size(); ++i) {
                if (i > startIdx) sig += ",";
                sig += params[i].second.toString();
            }
            sig += ")";
            return sig;
        };

        auto localOverloads = getAllStaticMethodOverloads(methodName);
        for (const auto& overload : localOverloads) {
            std::string sig = getSignature(overload);
            if (seenSignatures.insert(sig).second) {
                allOverloads.push_back(overload);
            }
        }

        auto parent = getParentClass();
        while (parent) {
            auto parentOverloads = parent->getAllStaticMethodOverloads(methodName);
            for (const auto& overload : parentOverloads) {
                std::string sig = getSignature(overload);
                if (seenSignatures.insert(sig).second) {
                    allOverloads.push_back(overload);
                }
            }
            parent = parent->getParentClass();
        }

        return allOverloads;
    }

    std::shared_ptr<MethodDefinition> ClassDefinition::findInstanceMethodBySignatureInHierarchy(
        const std::string& methodName,
        const std::vector<std::pair<std::string, value::ParameterType>>& parameters) const
    {
        auto method = findInstanceMethodBySignature(methodName, parameters);
        if (method) {
            return method;
        }

        return traverseHierarchyForMethod([&](const ClassDefinition* classDef) {
            return classDef->findInstanceMethodBySignature(methodName, parameters);
        });
    }

    std::shared_ptr<MethodDefinition> ClassDefinition::findStaticMethodBySignatureInHierarchy(
        const std::string& methodName,
        const std::vector<std::pair<std::string, value::ParameterType>>& parameters) const
    {
        auto method = findStaticMethodBySignature(methodName, parameters);
        if (method) {
            return method;
        }

        return traverseHierarchyForMethod([&](const ClassDefinition* classDef) {
            return classDef->findStaticMethodBySignature(methodName, parameters);
        });
    }

    std::shared_ptr<MethodDefinition> ClassDefinition::findInstanceMethodInHierarchy(const vm::MethodSignature& signature) const
    {
        return findInstanceMethodInHierarchy(signature.getMethodName(), signature.getParameterCount());
    }

    std::shared_ptr<MethodDefinition> ClassDefinition::findStaticMethodInHierarchy(const vm::MethodSignature& signature) const
    {
        return findStaticMethodInHierarchy(signature.getMethodName(), signature.getParameterCount());
    }

    std::vector<std::shared_ptr<MethodDefinition>> ClassDefinition::getSyntheticInstanceMethodOverloads(
        const std::string& methodName) const
    {
        auto it = syntheticInstanceMethods.find(methodName);
        return it != syntheticInstanceMethods.end() ? it->second : std::vector<std::shared_ptr<MethodDefinition>>{};
    }

    ClassDefinition::MethodLookupResult ClassDefinition::findOverrideOf(
        const MethodDefinition& declared, const std::string& declaringType,
        const environment::Environment& environment) const
    {
        // The name a compiled call of `declared` carries ("Base::m/int,Label").
        const std::string callName =
            SignatureUtils::buildQualifiedName(declaringType, declared.getName(), declared.getTypeSignature());
        size_t arity = declared.getParameters().size();
        if (!declared.isStatic() && arity > 0)
        {
            --arity;  // `this`
        }
        return findInstanceMethodForCallNameCached(callName, arity, environment);
    }

    std::string ClassDefinition::selfType() const
    {
        std::string arguments;
        for (const auto& parameter : genericParameters)
        {
            arguments += (arguments.empty() ? "" : ",") + parameter.name;
        }
        return arguments.empty() ? name : name + "<" + arguments + ">";
    }
}
