#include "ClassDefinition.hpp"
#include <algorithm>
#include <set>
#include "SignatureUtils.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeSubstitutionService.hpp"
#include "../../vm/MethodSignature.hpp"

namespace runtimeTypes::klass
{
    namespace
    {
        // The parameter types of `method` with `bindings` applied, without
        // spaces and `?`. A generic method's own type parameters are not
        // told apart from the class's, so its signature stays as declared.
        std::string canonicalSignature(const MethodDefinition& method,
                                       const std::unordered_map<std::string, std::string>& bindings,
                                       const ::types::TypeSubstitutionService& substitution)
        {
            const bool substitute = !bindings.empty() && method.getGenericTypeParameters().empty();
            std::string signature;
            const auto& params = method.getParametersWithTypes();
            for (const auto& [name, type] : params) {
                if (name == "this") continue;
                const std::string declared = ::types::TypeConversionUtils::getTypeDisplayName(type);
                signature += substitute ? substitution.resolveGenericType(declared, bindings) : declared;
                signature += ";";
            }
            return SignatureUtils::withoutNullability(::types::TypeConversionUtils::canonicalTypeName(signature));
        }
    }

    bool ClassDefinition::isSubclassOf(const std::string& className) const
    {
        if (parentClassName == className) {
            return true;
        }

        auto current = parentClass.lock();
        int depth = 0;

        while (current && depth < MAX_INHERITANCE_DEPTH) {
            if (current->getName() == className) {
                return true;
            }
            current = current->parentClass.lock();
            depth++;
        }

        return false;
    }

    bool ClassDefinition::hasUnresolvedAncestor() const
    {
        if (!hasParentClass()) {
            return false;
        }

        auto current = parentClass.lock();
        int depth = 0;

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
        int depth = 0;

        while (current && depth < MAX_INHERITANCE_DEPTH) {
            chain.push_back(current);
            current = current->parentClass.lock();
            depth++;
        }

        return chain;
    }

    std::vector<std::string> ClassDefinition::getUnimplementedAbstractMethods() const
    {
        std::vector<std::string> unimplemented;

        for (const auto& methodName : abstractMethods) {
            unimplemented.push_back(methodName);
        }

        auto chain = getInheritanceChain();
        for (const auto& parentClass : chain) {
            if (parentClass && parentClass->isAbstract()) {
                for (const auto& abstractMethod : parentClass->getAbstractMethods()) {
                    // An abstract method is implemented when any class in the
                    // chain between `this` and the declaring class provides a
                    // non-abstract override with the same arity.
                    bool isImplemented = false;

                    auto abstractMethodDef = parentClass->getInstanceMethod(abstractMethod);
                    if (!abstractMethodDef) {
                        continue;
                    }

                    size_t requiredArgCount = abstractMethodDef->getParameters().size();
                    // findInstanceMethod expects parameter count WITHOUT 'this'.
                    size_t argCountWithoutThis = (requiredArgCount > 0) ? requiredArgCount - 1 : 0;

                    auto implementingMethod = findInstanceMethod(abstractMethod, argCountWithoutThis);
                    if (implementingMethod && !implementingMethod->isAbstract()) {
                        isImplemented = true;
                    }

                    if (!isImplemented) {
                        for (const auto& intermediateClass : chain) {
                            if (intermediateClass == parentClass) {
                                break;
                            }

                            auto intermediateMethod = intermediateClass->findInstanceMethod(abstractMethod, argCountWithoutThis);
                            if (intermediateMethod && !intermediateMethod->isAbstract()) {
                                isImplemented = true;
                                break;
                            }
                        }
                    }

                    if (!isImplemented && std::find(unimplemented.begin(), unimplemented.end(), abstractMethod) == unimplemented.end()) {
                        unimplemented.push_back(abstractMethod);
                    }
                }
            }
        }

        return unimplemented;
    }

    bool ClassDefinition::hasAllAbstractMethodsImplemented() const
    {
        if (abstractClass) {
            return true;
        }

        auto unimplemented = getUnimplementedAbstractMethods();
        return unimplemented.empty();
    }

    std::vector<std::unordered_map<std::string, std::string>> ClassDefinition::ancestorTypeBindings() const
    {
        const ::types::TypeSubstitutionService substitution;
        std::vector<std::unordered_map<std::string, std::string>> levels;
        std::shared_ptr<ClassDefinition> child;
        for (auto parent = parentClass.lock();
             parent && levels.size() < static_cast<size_t>(MAX_INHERITANCE_DEPTH); parent = parent->parentClass.lock())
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
        // to stay a candidate and made `a.take(xs)` ambiguous.
        const auto levels = ancestorTypeBindings();
        size_t level = 0;
        const ::types::TypeSubstitutionService substitution;
        std::set<std::string> overridden;  // signatures declared below `parent`
        for (const auto& overload : localOverloads) {
            overridden.insert(canonicalSignature(*overload, {}, substitution));
        }

        auto parent = getParentClass();
        while (parent) {
            const std::unordered_map<std::string, std::string> bindings =
                level < levels.size() ? levels[level] : std::unordered_map<std::string, std::string>{};
            ++level;
            auto parentOverloads = parent->getAllInstanceMethodOverloads(methodName);
            std::vector<std::string> declaredHere;
            for (const auto& overload : parentOverloads) {
                const std::string bound = canonicalSignature(*overload, bindings, substitution);
                declaredHere.push_back(bound);
                const bool usesTypeParameters = bound != canonicalSignature(*overload, {}, substitution);
                if (usesTypeParameters && overridden.count(bound)) {
                    continue;
                }
                std::string sig = getSignature(overload);
                if (seenSignatures.insert(sig).second) {
                    allOverloads.push_back(overload);
                }
            }
            overridden.insert(declaredHere.begin(), declaredHere.end());
            parent = parent->getParentClass();
        }

        return allOverloads;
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

    ClassDefinition::MethodLookupResult ClassDefinition::findOverrideOf(const MethodDefinition& declared) const
    {
        // The call name a compiled call to `declared` carries ("m/int,Label"):
        // findInstanceMethodForCallNameCached compares it with each
        // candidate's getTypeSignature(), substituting the chain's type
        // arguments, so `Base<T>.f(T)` finds `Sub extends Base<Int>`'s f(Int).
        const std::string signature = declared.getTypeSignature();
        const std::string callName = signature.empty() ? declared.getName() : declared.getName() + "/" + signature;
        size_t arity = declared.getParameters().size();
        if (!declared.isStatic() && arity > 0)
        {
            --arity;  // `this`
        }
        return findInstanceMethodForCallNameCached(callName, arity);
    }
}
