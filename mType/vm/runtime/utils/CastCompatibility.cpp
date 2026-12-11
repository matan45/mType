#include "CastCompatibility.hpp"
#include "RuntimeSubtypeChecker.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        using ::types::TypeConversionUtils;

        bool isPrimitiveName(const std::string& name)
        {
            return name == "int" || name == "float" || name == "bool" || name == "string" || name == "void";
        }
    }

    bool CastCompatibility::hasUnknownTypeArguments(const std::string& typeName,
                                                    const environment::Environment* env)
    {
        if (!env || typeName.find('<') == std::string::npos)
        {
            return false;
        }
        for (const auto& identifier : TypeConversionUtils::typeIdentifiers(typeName))
        {
            if (!isPrimitiveName(identifier) && !env->findClass(identifier) && !env->findInterface(identifier))
            {
                return true;
            }
        }
        return false;
    }

    bool CastCompatibility::canCast(const runtimeTypes::klass::ClassDefinition& classDef,
                                    const std::string& receiverType,
                                    const std::string& targetType,
                                    const environment::Environment* env)
    {
        if (targetType.find('<') == std::string::npos)
        {
            return RuntimeSubtypeChecker::isInstance(classDef, receiverType, targetType, env);
        }
        // A generic class whose instance recorded no arguments, or recorded
        // a type parameter's name, has unknown arguments; so has a target
        // that names a type parameter.
        const bool receiverUnknown =
            (!classDef.getGenericParameters().empty() && receiverType.find('<') == std::string::npos) ||
            hasUnknownTypeArguments(receiverType, env);
        if (receiverUnknown || hasUnknownTypeArguments(targetType, env))
        {
            return RuntimeSubtypeChecker::isInstance(
                classDef, receiverType, TypeConversionUtils::extractBaseTypeName(targetType), env);
        }
        return RuntimeSubtypeChecker::isInstance(classDef, receiverType, targetType, env);
    }
}
