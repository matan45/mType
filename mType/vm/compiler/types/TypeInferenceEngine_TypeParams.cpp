#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include <cctype>
#include <optional>
#include <unordered_map>
#include <string>
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::types
{
    namespace
    {
        // "Item[][]" -> "Item"
        std::string stripArraySuffixes(std::string typeName)
        {
            while (typeName.size() >= 2 && typeName.compare(typeName.size() - 2, 2, "[]") == 0)
            {
                typeName.resize(typeName.size() - 2);
            }
            return typeName;
        }
    }

    bool TypeInferenceEngine::isReceiverTypeParameterName(
        const std::string& typeName,
        const std::string& receiverClassName) const
    {
        if (!environment)
        {
            return false;
        }

        // Resolve bindings first (same order as isUnresolvedGenericReturnTypeName):
        // a parameter already bound to a concrete type (Item -> Apple) is not
        // a parameter name any more.
        std::string name = stripArraySuffixes(
            ::types::TypeConversionUtils::stripNullable(resolveGenericType(typeName)));
        std::string receiver = ::types::TypeConversionUtils::extractBaseTypeName(
            ::types::TypeConversionUtils::stripNullable(receiverClassName));
        if (name.empty() || receiver.empty())
        {
            return false;
        }

        // Walk the receiver and its ancestors: an inherited method's return
        // type is spelled with the declaring ancestor's parameter names.
        for (auto cls = environment->findClass(receiver); cls; cls = cls->getParentClass())
        {
            if (cls->hasGenericParameter(name))
            {
                return true;
            }
        }
        return false;
    }

    bool TypeInferenceEngine::isUnboundGenericReturn(
        const bytecode::BytecodeProgram::FunctionMetadata* metadata) const
    {
        if (!metadata || metadata->genericTypeParameters.empty() || metadata->returnType.empty()) {
            return false;
        }

        std::string base = metadata->returnType;
        if (!base.empty() && base.back() == '?') {
            base.pop_back();
        }
        if (base.size() >= 2 && base.compare(base.size() - 2, 2, "[]") == 0) {
            base = base.substr(0, base.size() - 2);
        }

        for (const auto& g : metadata->genericTypeParameters) {
            if (g == base) {
                return resolveGenericType(base) == base;
            }
        }
        return false;
    }

    std::string TypeInferenceEngine::applyGenericMethodReturnSubstitutions(
        std::string returnType,
        ast::MethodCallNode* methodCall,
        const std::vector<std::string>& genericTypeParameters) const
    {
        if (!methodCall || !methodCall->hasGenericTypeArguments() || genericTypeParameters.empty())
        {
            return returnType;
        }

        auto substituted = substituteCallTypeArguments(
            returnType, genericTypeParameters, methodCall->getGenericTypeArguments());
        return substituted ? *substituted : returnType;
    }

    std::string TypeInferenceEngine::getMethodDefinitionReturnTypeName(
        const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method,
        ast::MethodCallNode* methodCall) const
    {
        if (!method)
        {
            return "";
        }

        std::string returnType;
        if (auto unifiedReturn = method->getUnifiedReturnType())
        {
            returnType = unifiedReturn->toString();
        }
        else
        {
            returnType = ::types::TypeConversionUtils::getTypeDisplayName(method->getReturnType());
        }

        std::vector<std::string> genericParams;
        genericParams.reserve(method->getGenericTypeParameters().size());
        for (const auto& param : method->getGenericTypeParameters())
        {
            genericParams.push_back(param.name);
        }

        return applyGenericMethodReturnSubstitutions(returnType, methodCall, genericParams);
    }

    value::ValueType TypeInferenceEngine::classifyReturnTypeName(const std::string& returnType) const
    {
        std::string normalized = ::types::TypeConversionUtils::stripNullable(resolveGenericType(returnType));

        if (::types::TypeConversionUtils::containsGenericTypeParameter(normalized))
        {
            return value::ValueType::VOID;
        }

        if (normalized == "int") return value::ValueType::INT;
        if (normalized == "float") return value::ValueType::FLOAT;
        if (normalized == "string") return value::ValueType::STRING;
        if (normalized == "bool") return value::ValueType::BOOL;
        if (normalized == "void") return value::ValueType::VOID;
        if (::types::TypeConversionUtils::hasArraySuffix(normalized) ||
            normalized.find("Array<") == 0) {
            return value::ValueType::ARRAY;
        }
        if (!normalized.empty()) return value::ValueType::OBJECT;
        return value::ValueType::VOID;
    }

    bool TypeInferenceEngine::isUnresolvedGenericReturnTypeName(const std::string& returnType) const
    {
        std::string resolved = ::types::TypeConversionUtils::stripNullable(resolveGenericType(returnType));
        return ::types::TypeConversionUtils::containsGenericTypeParameter(resolved);
    }

    std::optional<std::string> TypeInferenceEngine::substituteMethodTypeParameter(
        const std::string& returnType,
        const std::unordered_map<std::string, std::string>& substitutions)
    {
        // A bare nullable parameter ("T?") stays unsubstituted: the call site
        // reports it as unknown rather than as a non-null class.
        if (::types::TypeConversionUtils::isNullableType(returnType) &&
            substitutions.count(::types::TypeConversionUtils::stripNullable(returnType)) > 0)
        {
            return std::nullopt;
        }

        // MYT-600: substitute anywhere in the type ("Bx<U[]>", "Two<T, T[]>"),
        // not only a whole "T" or the element of "T[]". The result spells
        // generic arguments without spaces ("Two<Num,Num[]>").
        std::string substituted = ::types::TypeSubstitutionService().resolveGenericType(returnType, substitutions);
        auto withoutSpaces = [](std::string name) {
            name.erase(std::remove(name.begin(), name.end(), ' '), name.end());
            return name;
        };
        if (withoutSpaces(substituted) == withoutSpaces(returnType))
        {
            return std::nullopt;
        }
        return substituted;
    }

    std::optional<std::string> TypeInferenceEngine::substituteCallTypeArguments(
        const std::string& returnType,
        const std::vector<std::string>& genericTypeParameters,
        const std::vector<std::string>& genericTypeArgs)
    {
        std::unordered_map<std::string, std::string> substitutions;
        for (size_t i = 0; i < genericTypeParameters.size() && i < genericTypeArgs.size(); ++i)
        {
            substitutions[genericTypeParameters[i]] = genericTypeArgs[i];
        }
        if (substitutions.empty())
        {
            return std::nullopt;
        }
        return substituteMethodTypeParameter(returnType, substitutions);
    }

    bool TypeInferenceEngine::mentionsUnboundTypeParameter(
        const std::string& typeName,
        const std::vector<std::string>& genericTypeParameters) const
    {
        // Scan every identifier: "Bx<T>" and "Two<Num, T[]>" mention T as much
        // as a bare "T" does (MYT-600).
        std::string token;
        for (size_t i = 0; i <= typeName.size(); ++i)
        {
            const char c = (i < typeName.size()) ? typeName[i] : ' ';
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '_')
            {
                token += c;
                continue;
            }
            if (!token.empty() &&
                std::find(genericTypeParameters.begin(), genericTypeParameters.end(), token) !=
                    genericTypeParameters.end() &&
                resolveGenericType(token) == token)
            {
                return true;
            }
            token.clear();
        }
        return false;
    }
}
