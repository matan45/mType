#include "LambdaInterface.hpp"
#include <unordered_map>
#include "CastCompatibility.hpp"
#include "RuntimeSubtypeChecker.hpp"
#include "TypeArgResolution.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    std::string LambdaInterface::of(const BytecodeLambda& lambda)
    {
        if (!lambda.interfaceType)
        {
            return "";
        }
        const std::string& declared = *lambda.interfaceType;
        if (declared.find('<') == std::string::npos)
        {
            return declared;
        }
        std::unordered_map<std::string, std::string> bindings;
        for (const auto& name : ::types::TypeConversionUtils::typeIdentifiers(declared))
        {
            std::string storage;
            if (const auto* bound = resolveTypeParamInLambda(lambda, name, storage))
            {
                bindings[name] = *bound;
            }
        }
        return bindings.empty() ? declared : ::types::TypeSubstitutionService().resolveGenericType(declared, bindings);
    }

    bool LambdaInterface::isInstance(const value::Value& lambda, const std::string& targetType,
                                     const environment::Environment* env)
    {
        if (targetType == "Object")
        {
            return true;
        }
        const std::string type = of(*value::asLambda(lambda));
        return !type.empty() && RuntimeSubtypeChecker::isSubtype(type, targetType, env);
    }

    bool LambdaInterface::canCast(const value::Value& lambda, const std::string& targetType,
                                  const environment::Environment* env)
    {
        if (targetType == "Object")
        {
            return true;
        }
        const std::string type = of(*value::asLambda(lambda));
        return !type.empty() && CastCompatibility::canCastInterface(type, targetType, env);
    }
}
