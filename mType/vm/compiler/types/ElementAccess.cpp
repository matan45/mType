#include "ElementAccess.hpp"
#include <cstddef>
#include "DeclaredMethods.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;

    namespace
    {
        // A list or a map was meant to be read and written by its methods.
        std::string methodsInstead(const environment::Environment& environment, const std::string& typeName)
        {
            const std::string baseName = TypeConversionUtils::extractBaseTypeName(typeName);
            const auto has = [&](const char* method, size_t argCount) {
                using Result = DeclaredMethods::Result;
                return DeclaredMethods::byClass(environment, baseName, method, argCount) == Result::Yes ||
                       DeclaredMethods::byInterface(environment, baseName, method, argCount) == Result::Yes;
            };
            if (!has("get", 1)) return "";
            const char* store = has("set", 2) ? " and set(...)" : has("put", 2) ? " and put(...)" : "";
            return std::string(". Use get(...)") + store;
        }
    }

    ElementAccess::ArrayShape ElementAccess::shapeOf(const environment::Environment& environment,
                                                     const std::string& typeName)
    {
        const std::string name = TypeConversionUtils::stripNullable(typeName);
        if (name.empty())
        {
            return ArrayShape::Unknown;
        }
        // The spellings TypeInferenceEngine::valueTypeOfName takes for an
        // array, and the legacy `array` keyword.
        if (TypeConversionUtils::hasArraySuffix(name) || name.rfind("Array<", 0) == 0 || name == "Array" ||
            name == "array")
        {
            return ArrayShape::Array;
        }
        const std::string baseName = TypeConversionUtils::extractBaseTypeName(name);
        const bool isKnown = environment.findClass(baseName) || environment.findInterface(baseName);
        return baseName != "Object" && isKnown ? ArrayShape::NotArray : ArrayShape::Unknown;
    }

    std::string ElementAccess::errorText(const environment::Environment& environment, const std::string& typeName)
    {
        return "Cannot index a value of type '" + typeName + "': only arrays have elements" +
               methodsInstead(environment, typeName);
    }
}
