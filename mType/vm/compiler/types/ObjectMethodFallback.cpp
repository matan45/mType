#include "ObjectMethodFallback.hpp"
#include <memory>
#include "DeclaredMethods.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../errors/EnvironmentException.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../MethodSignature.hpp"

namespace vm::compiler::types
{
    namespace
    {
        constexpr const char* OBJECT = "Object";

        // Whether a type other than Object gives the method a meaning of its
        // own, with any argument count. True for an unknown type.
        bool declaresOwn(const environment::Environment& env, const std::string& type, const std::string& methodName)
        {
            const std::string base = ::types::TypeConversionUtils::extractBaseTypeName(
                ::types::TypeConversionUtils::stripNullable(type));
            auto classDef = env.findClass(base);
            if (!classDef)
            {
                return !env.findInterface(base) ||
                       DeclaredMethods::byInterface(env, base, methodName, 0) != DeclaredMethods::Result::No;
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
        const auto byInterface = DeclaredMethods::byInterface(env, base, methodName, argCount);
        const auto byObject = DeclaredMethods::byClass(env, OBJECT, methodName, argCount);
        return byObject > byInterface ? OBJECT : receiverType;
    }

    void ObjectMethodFallback::requireArgumentCount(const environment::Environment& env,
                                                    const std::vector<std::string>& receiverTypes,
                                                    const std::string& methodName, size_t argCount,
                                                    const ast::SourceLocation& location)
    {
        if (DeclaredMethods::byClass(env, OBJECT, methodName, argCount) != DeclaredMethods::Result::OtherArity)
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
        if (DeclaredMethods::byClass(env, OBJECT, methodName, argCount) != DeclaredMethods::Result::Yes)
        {
            return methodName;
        }
        for (const auto& bound : bounds)
        {
            const std::string name = ::types::TypeConversionUtils::stripNullable(bound);
            if (DeclaredMethods::byInterface(env, name, methodName, argCount) == DeclaredMethods::Result::Yes)
            {
                return methodName;
            }
        }
        // Object has one method of each name.
        const auto method = env.findClass(OBJECT)->getAllInstanceMethodOverloads(methodName).front();
        return vm::MethodSignature::fromMethodDefinition(method.get()).toMangledName(OBJECT, false);
    }
}
