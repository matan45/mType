#include "InterfaceMemberLookup.hpp"
#include <deque>
#include <string>
#include <unordered_set>
#include <utility>
#include "../../environment/Environment.hpp"
#include "../../types/TypeConversionUtils.hpp"

namespace reflection
{
    namespace
    {
        // The value type of a signature's declared type. A non-generic
        // declared type can arrive as a class type named "int" (InterfaceRegistrar).
        value::ValueType valueTypeOf(const ::types::UnifiedTypePtr& type)
        {
            if (!type) return value::ValueType::VOID;
            if (type->isPrimitive() || type->isVoid() || type->isArray() || type->isLambda())
            {
                return type->toValueType();
            }
            return ::types::TypeConversionUtils::stringToValueType(type->getName());
        }

        std::shared_ptr<runtimeTypes::klass::MethodDefinition> abstractMethod(
            const runtimeTypes::klass::MethodSignature& signature, const std::string& ifaceName)
        {
            std::vector<std::pair<std::string, value::ParameterType>> params;
            params.emplace_back("this", value::ParameterType::forInterface(ifaceName));
            for (const auto& [name, type] : signature.parameters)
            {
                params.emplace_back(name, value::ParameterType(valueTypeOf(type)));
            }
            auto method = std::make_shared<runtimeTypes::klass::MethodDefinition>(
                signature.name, valueTypeOf(signature.returnType), params, nullptr, false, ast::AccessModifier::PUBLIC);
            method->setAbstract(true);
            method->setUnifiedReturnType(signature.returnType);
            method->setReturnNullable(signature.returnNullable);
            method->setUnifiedParameters(signature.parameters);
            method->setParameterNullable(signature.parameterNullable);
            method->setGenericTypeParameters(signature.genericParameters);
            method->setDeclaringClassName(ifaceName);
            return method;
        }
    }

    std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>> InterfaceMemberLookup::abstractMethods(
        const runtimeTypes::klass::InterfaceDefinition& iface)
    {
        std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>> methods;
        for (const auto& signature : iface.getMethodSignatures())
        {
            methods.push_back(abstractMethod(signature, iface.getName()));
        }
        return methods;
    }

    std::vector<InterfaceMemberLookup::InterfacePtr> InterfaceMemberLookup::superInterfaces(
        const runtimeTypes::klass::InterfaceDefinition& iface, const environment::Environment& env)
    {
        std::vector<InterfacePtr> result;
        std::unordered_set<const runtimeTypes::klass::InterfaceDefinition*> seen{&iface};
        std::deque<const runtimeTypes::klass::InterfaceDefinition*> pending{&iface};
        while (!pending.empty())
        {
            const auto* current = pending.front();
            pending.pop_front();
            for (const auto& extended : current->getExtendedInterfaces())
            {
                auto parent = env.findInterface(::types::TypeConversionUtils::extractBaseTypeName(extended));
                if (!parent || !seen.insert(parent.get()).second) continue;
                result.push_back(parent);
                pending.push_back(parent.get());
            }
        }
        return result;
    }
}
