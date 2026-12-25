#include "LambdaInterface.hpp"
#include "CastCompatibility.hpp"
#include "RuntimeSubtypeChecker.hpp"
#include "TypeArgResolution.hpp"
#include "../../../types/TypeConversionUtils.hpp"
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
        if (declared.find(bytecode::TYPE_PARAMETER_MARK) == std::string::npos)
        {
            return declared;
        }
        // Spelled as an object names its type: "Fn<Int,Int>".
        return ::types::TypeConversionUtils::canonicalTypeName(
            replaceMarkedNames(declared, [&lambda](const std::string& name, std::string& storage) {
                return resolveTypeParamInLambda(lambda, name, storage);
            }));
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
