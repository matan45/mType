#include "CastCompatibility.hpp"
#include <algorithm>
#include <cstddef>
#include <string_view>
#include <unordered_set>
#include "RuntimeSubtypeChecker.hpp"
#include "UnknownTypeArgument.hpp"
#include "../../compiler/types/SupertypeProjector.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        using ::types::TypeConversionUtils;
        using ::types::TypeSubstitutionService;

        bool isKnownName(const std::string& name, const environment::Environment& env)
        {
            static const std::unordered_set<std::string> builtIn{"int",  "float",  "bool",    "string",
                                                                 "void", "Object", "Promise", "Array"};
            return builtIn.count(name) != 0 || env.findClass(name) || env.findInterface(name);
        }

        // "T", not "Box<T>" or "T[]".
        bool isUnknownName(const std::string& type, const environment::Environment& env)
        {
            const auto identifiers = TypeConversionUtils::typeIdentifiers(type);
            return type == UNKNOWN_TYPE_ARGUMENT ||
                   (identifiers.size() == 1 && identifiers.front() == type && !isKnownName(type, env));
        }

        bool agree(std::string_view left, std::string_view right, const environment::Environment& env)
        {
            while (left.ends_with("[]") && right.ends_with("[]"))
            {
                left.remove_suffix(2);
                right.remove_suffix(2);
            }
            const std::string leftType(left);
            const std::string rightType(right);
            if (leftType == rightType || isUnknownName(leftType, env) || isUnknownName(rightType, env))
            {
                return true;
            }
            const TypeSubstitutionService substitution;
            const auto leftArguments = substitution.extractTypeArguments(leftType);
            const auto rightArguments = substitution.extractTypeArguments(rightType);
            return !leftArguments.empty() && !left.ends_with("[]") && !right.ends_with("[]") &&
                   TypeConversionUtils::extractBaseTypeName(leftType) ==
                       TypeConversionUtils::extractBaseTypeName(rightType) &&
                   std::equal(leftArguments.begin(), leftArguments.end(), rightArguments.begin(), rightArguments.end(),
                              [&env](const std::string& a, const std::string& b) { return agree(a, b, env); });
        }

        // "Box<*>" for a generic type that recorded no arguments.
        std::string withArguments(size_t count, const std::string& receiverType)
        {
            if (count == 0 || receiverType.find('<') != std::string::npos)
            {
                return receiverType;
            }
            std::string type = receiverType + "<";
            for (size_t i = 0; i < count; ++i)
            {
                type += std::string(i > 0 ? "," : "") + UNKNOWN_TYPE_ARGUMENT;
            }
            return type + ">";
        }
    }

    bool CastCompatibility::hasUnknownTypeArguments(const std::string& typeName,
                                                    const environment::Environment* env)
    {
        if (!env || typeName.find('<') == std::string::npos)
        {
            return false;
        }
        const auto identifiers = TypeConversionUtils::typeIdentifiers(typeName);
        return namesUnknownArgument(typeName) ||
               !std::all_of(identifiers.begin(), identifiers.end(),
                            [env](const std::string& name) { return isKnownName(name, *env); });
    }

    bool CastCompatibility::mayBeSameType(const std::string& left, const std::string& right,
                                          const environment::Environment* env)
    {
        if (left == right)
        {
            return true;
        }
        const std::string leftName = RuntimeSubtypeChecker::comparedName(left);
        const std::string rightName = RuntimeSubtypeChecker::comparedName(right);
        return leftName == rightName || (env && agree(leftName, rightName, *env));
    }

    bool CastCompatibility::canCast(const runtimeTypes::klass::ClassDefinition& classDef,
                                    const std::string& receiverType,
                                    const std::string& targetType,
                                    const environment::Environment* env)
    {
        // Telling a final miss from an open one is only paid for on the way to
        // an error.
        return RuntimeSubtypeChecker::isInstance(classDef, receiverType, targetType, env) ||
               mayFit(receiverType, classDef.getGenericParameters().size(), targetType, env);
    }

    bool CastCompatibility::canCastInterface(const std::string& interfaceType, const std::string& targetType,
                                             const environment::Environment* env)
    {
        const auto definition = env ? env->findInterface(TypeConversionUtils::extractBaseTypeName(interfaceType)) : nullptr;
        return RuntimeSubtypeChecker::isSubtype(interfaceType, targetType, env) ||
               (definition && mayFit(interfaceType, definition->getGenericParameters().size(), targetType, env));
    }

    bool CastCompatibility::mayFit(const std::string& type, size_t parameterCount, const std::string& targetType,
                                   const environment::Environment* env)
    {
        if (!env || targetType.find('<') == std::string::npos)
        {
            return false;
        }
        const auto seen = compiler::types::SupertypeProjector(*env).project(
            withArguments(parameterCount, RuntimeSubtypeChecker::comparedName(type)),
            TypeConversionUtils::extractBaseTypeName(RuntimeSubtypeChecker::comparedName(targetType)));
        return seen && mayBeSameType(*seen, targetType, env);
    }
}
