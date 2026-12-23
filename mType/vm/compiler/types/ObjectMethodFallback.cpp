#include "ObjectMethodFallback.hpp"
#include <memory>
#include <unordered_set>
#include "../../../environment/Environment.hpp"
#include "../../../errors/EnvironmentException.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    namespace
    {
        constexpr const char* OBJECT = "Object";

        enum class Declared { No, OtherArity, Yes };

        Declared declaredByObject(const environment::Environment& env, const std::string& methodName, size_t argCount)
        {
            const auto object = env.findClass(OBJECT);
            if (!object)
            {
                return Declared::No;
            }
            Declared result = Declared::No;
            for (const auto& overload : object->getAllInstanceMethodOverloads(methodName))
            {
                // getParameters() counts `this`.
                if (overload->getParameters().size() == argCount + 1)
                {
                    return Declared::Yes;
                }
                result = Declared::OtherArity;
            }
            return result;
        }

        // Whether the interface `name` or one it extends declares the method.
        Declared declaredByInterface(const environment::Environment& env, const std::string& name,
                                     const std::string& methodName, size_t argCount)
        {
            Declared result = Declared::No;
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
                if (iface->findMethod(methodName, argCount) && !iface->redeclaresObjectMethod(methodName, argCount))
                {
                    return Declared::Yes;
                }
                if (iface->hasMethod(methodName))
                {
                    result = Declared::OtherArity;
                }
                const auto& extended = iface->getExtendedInterfaces();
                pending.insert(pending.end(), extended.begin(), extended.end());
            }
            return result;
        }

        // Whether a type other than Object gives the method a meaning of its
        // own, with any argument count. True for an unknown type.
        bool declaresOwn(const environment::Environment& env, const std::string& type, const std::string& methodName)
        {
            const std::string base = ::types::TypeConversionUtils::extractBaseTypeName(
                ::types::TypeConversionUtils::stripNullable(type));
            auto classDef = env.findClass(base);
            if (!classDef)
            {
                return !env.findInterface(base) || declaredByInterface(env, base, methodName, 0) != Declared::No;
            }
            for (; classDef; classDef = classDef->getParentClass())
            {
                if (classDef->getName() != OBJECT && !classDef->getAllInstanceMethodOverloads(methodName).empty())
                {
                    return true;
                }
            }
            return false;
        }
    }

    std::string ObjectMethodFallback::receiverTypeOf(const environment::Environment& env,
                                                     const std::string& receiverType,
                                                     const std::string& methodName, size_t argCount)
    {
        const std::string receiver = ::types::TypeConversionUtils::stripNullable(receiverType);
        if (::types::TypeConversionUtils::hasArraySuffix(receiver))
        {
            return OBJECT;
        }
        if (::types::BuiltinPromise::isNamedBy(receiver, &env))
        {
            return ::types::BuiltinPromise::memberClass(receiverType, &env);  // MYT-724
        }
        const std::string base = ::types::TypeConversionUtils::extractBaseTypeName(receiver);
        if (base.empty() || env.findClass(base) || !env.findInterface(base))
        {
            return receiverType;
        }
        // A wrong argument count is reported against whichever declares the
        // name: the interface first.
        const Declared byInterface = declaredByInterface(env, base, methodName, argCount);
        const Declared byObject = declaredByObject(env, methodName, argCount);
        return byObject > byInterface ? OBJECT : receiverType;
    }

    void ObjectMethodFallback::requireArgumentCount(const environment::Environment& env,
                                                    const std::vector<std::string>& receiverTypes,
                                                    const std::string& methodName, size_t argCount,
                                                    const ast::SourceLocation& location)
    {
        if (declaredByObject(env, methodName, argCount) != Declared::OtherArity)
        {
            return;
        }
        for (const auto& type : receiverTypes)
        {
            if (declaresOwn(env, type, methodName))
            {
                return;  // checked against that declaration
            }
        }
        const auto overloads = env.findClass(OBJECT)->getAllInstanceMethodOverloads(methodName);
        throw errors::EnvironmentException(
            "Method '" + methodName + "' expects " + std::to_string(overloads.front()->getParameters().size() - 1) +
            " parameter(s) but got " + std::to_string(argCount),
            location);
    }

    std::string ObjectMethodFallback::callNameOnTypeParameter(const environment::Environment& env,
                                                              const std::vector<std::string>& bounds,
                                                              const std::string& methodName, size_t argCount)
    {
        if (declaredByObject(env, methodName, argCount) != Declared::Yes)
        {
            return methodName;
        }
        for (const auto& bound : bounds)
        {
            const std::string name = ::types::TypeConversionUtils::stripNullable(bound);
            if (declaredByInterface(env, name, methodName, argCount) == Declared::Yes)
            {
                return methodName;
            }
        }
        return std::string(OBJECT) + "::" + methodName;
    }
}
