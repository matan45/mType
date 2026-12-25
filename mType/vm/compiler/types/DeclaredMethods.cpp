#include "DeclaredMethods.hpp"
#include <algorithm>
#include <unordered_set>
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/FunctionalMethod.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    using runtimeTypes::klass::FunctionalMethod;

    DeclaredMethods::Result DeclaredMethods::byClass(const environment::Environment& env, const std::string& name,
                                                     const std::string& methodName, size_t argCount)
    {
        const auto classDef = env.findClass(name);
        if (!classDef)
        {
            return Result::No;
        }
        Result result = Result::No;
        for (const auto& overload : classDef->getAllInstanceMethodOverloadsInHierarchy(methodName))
        {
            // The compiler registers `this` as a parameter, the language server
            // does not.
            const auto& parameters = overload->getParametersWithTypes();
            const size_t receivers = !parameters.empty() && parameters.front().first == "this" ? 1 : 0;
            if (parameters.size() == argCount + receivers)
            {
                return Result::Yes;
            }
            result = Result::OtherArity;
        }
        return result;
    }

    DeclaredMethods::Result DeclaredMethods::byInterface(const environment::Environment& env, const std::string& name,
                                                         const std::string& methodName, size_t argCount)
    {
        const auto receiver = env.findInterface(::types::TypeConversionUtils::extractBaseTypeName(name));
        Result result = Result::No;
        std::unordered_set<std::string> visited;
        std::vector<std::string> pending{name};
        while (!pending.empty())
        {
            const std::string current = ::types::TypeConversionUtils::extractBaseTypeName(pending.back());
            pending.pop_back();
            const auto iface = visited.insert(current).second ? env.findInterface(current) : nullptr;
            if (!iface)
            {
                continue;
            }
            // `equals(Object)` next to a method of its own: Object's.
            const auto* method = iface->findMethod(methodName, argCount);
            if (method && !FunctionalMethod::redeclaresObjectMethod(env, *receiver, *method))
            {
                return Result::Yes;
            }
            if (iface->hasMethod(methodName))
            {
                result = Result::OtherArity;
            }
            const auto& extended = iface->getExtendedInterfaces();
            pending.insert(pending.end(), extended.begin(), extended.end());
        }
        return result;
    }

    DeclaredMethods::Result DeclaredMethods::byBounds(const environment::Environment& env,
                                                      const std::vector<std::string>& bounds,
                                                      const std::string& methodName, size_t argCount)
    {
        Result result = byClass(env, "Object", methodName, argCount);
        for (const auto& bound : bounds)
        {
            const std::string base = ::types::TypeConversionUtils::extractBaseTypeName(
                ::types::TypeConversionUtils::stripNullable(bound));
            if (env.findClass(base))
            {
                result = std::max(result, byClass(env, base, methodName, argCount));
            }
            else if (env.findInterface(base))
            {
                result = std::max(result, byInterface(env, base, methodName, argCount));
            }
            else
            {
                return Result::Yes;
            }
        }
        return result;
    }
}
