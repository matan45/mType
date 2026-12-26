#include "ClassDefinition.hpp"
#include <algorithm>
#include <iterator>
#include <set>
#include <vector>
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

    std::vector<std::shared_ptr<MethodDefinition>> ClassDefinition::getAllStaticMethodOverloadsInHierarchy(const std::string& methodName) const
    {
        auto methods = getAllStaticMethodOverloads(methodName);
        // f(Apple) of a class hides the f(Apple?) of its parent: one signature (MYT-750).
        std::set<std::string> seen;
        const auto isNew = [&seen](const std::shared_ptr<MethodDefinition>& method) {
            return seen.insert(SignatureUtils::signatureType(OverrideSignature::exact(*method))).second;
        };
        std::erase_if(methods, [&isNew](const auto& method) { return !isNew(method); });
        for (auto parent = getParentClass(); parent; parent = parent->getParentClass())
        {
            const auto inherited = parent->getAllStaticMethodOverloads(methodName);
            std::copy_if(inherited.begin(), inherited.end(), std::back_inserter(methods), isNew);
        }
        return methods;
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
        // By the name a compiled call of `declared` carries ("Base::m/int,Label").
        const auto signature = vm::MethodSignature::fromMethodDefinition(&declared);
        return findInstanceMethodForCallNameCached(signature.toMangledName(declaringType, false),
                                                   signature.getParameterCount(), environment);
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
