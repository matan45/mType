#include "BuiltinPromise.hpp"
#include "TypeConversionUtils.hpp"
#include "../environment/Environment.hpp"

namespace types
{
    namespace
    {
        constexpr const char* PROMISE = "Promise";
        constexpr const char* OBJECT = "Object";
    }

    bool BuiltinPromise::isNamedBy(const std::string& typeName, const environment::Environment* env)
    {
        // The cheap test first: this runs for every class name the checker compares.
        if (typeName.compare(0, 7, PROMISE) != 0 || TypeConversionUtils::hasArraySuffix(typeName) ||
            TypeConversionUtils::extractBaseTypeName(TypeConversionUtils::stripNullable(typeName)) != PROMISE)
        {
            return false;
        }
        return !env || (!env->findClass(PROMISE) && !env->findInterface(PROMISE));
    }

    bool BuiltinPromise::isInstanceOf(const std::string& typeName, const environment::Environment* env)
    {
        return TypeConversionUtils::stripNullable(typeName) == OBJECT || isNamedBy(typeName, env);
    }

    std::string BuiltinPromise::memberClass(const std::string& typeName, const environment::Environment* env)
    {
        if (!isNamedBy(typeName, env))
        {
            return typeName;
        }
        return TypeConversionUtils::isNullableType(typeName) ? std::string(OBJECT) + "?" : OBJECT;
    }
}
