#include "StaticMemberOwner.hpp"
#include <vector>
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::overload
{
    StaticMemberOwner::ClassPtr StaticMemberOwner::methodOwner(const ClassPtr& classDef, const MethodPtr& method)
    {
        if (!method)
        {
            return nullptr;
        }
        for (auto current = classDef; current; current = current->getParentClass())
        {
            for (const auto& overload : current->getAllStaticMethodOverloads(method->getName()))
            {
                if (overload == method)
                {
                    return current;
                }
            }
        }
        return nullptr;
    }

    std::string StaticMemberOwner::mangledName(const ClassPtr& classDef, const std::string& receiverName,
                                               const std::string& methodName, const MethodPtr& method)
    {
        const auto owner = methodOwner(classDef, method);
        const std::string ownerName = owner ? owner->getName() : receiverName;

        // UnifiedType preserves generic signatures (e.g. UnaryFunction<T>).
        std::vector<std::string> typeNames;
        const auto& parameters = method->getUnifiedParameters();
        typeNames.reserve(parameters.size());
        for (const auto& [paramName, unifiedType] : parameters)
        {
            typeNames.push_back(runtimeTypes::klass::SignatureUtils::signatureType(
                unifiedType ? unifiedType->toString() : "void"));
        }

        const std::string signature = runtimeTypes::klass::SignatureUtils::generateTypeSignatureFromNames(typeNames);
        return runtimeTypes::klass::SignatureUtils::buildQualifiedName(ownerName, methodName, signature) + "$static";
    }

    std::string StaticMemberOwner::qualifiedStaticField(const environment::Environment& env,
                                                       const std::string& qualifiedName)
    {
        const size_t scope = qualifiedName.rfind("::");
        if (scope == std::string::npos)
        {
            return qualifiedName;
        }
        const std::string fieldName = qualifiedName.substr(scope + 2);
        const auto classDef = env.findClass(
            ::types::TypeConversionUtils::extractBaseTypeName(qualifiedName.substr(0, scope)));
        const auto owner = fieldOwner(classDef, fieldName);
        return owner && owner != classDef ? owner->getName() + "::" + fieldName : qualifiedName;
    }

    StaticMemberOwner::ClassPtr StaticMemberOwner::fieldOwner(const ClassPtr& classDef, const std::string& fieldName)
    {
        for (auto current = classDef; current; current = current->getParentClass())
        {
            if (current->getStaticFields().count(fieldName))
            {
                return current;
            }
        }
        return nullptr;
    }
}
