#include "DiamondCallee.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>
#include "CandidateBounds.hpp"
#include "../types/DiamondSpelling.hpp"
#include "../types/NullableSpelling.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::overload
{
    namespace
    {
        using ::types::TypeConversionUtils;

        const std::vector<std::pair<std::string, value::ParameterType>> NO_PARAMETERS;
    }

    DiamondCallee::DiamondCallee(const environment::Environment& environment,
                                 const runtimeTypes::klass::ClassDefinition& classDef, const Constructor* constructor)
        : environment(environment)
        , classDef(classDef)
        , function(CandidateBounds::seenByCaller(
              {classDef.getName(), classDef.getGenericParameters(), {},
               constructor ? constructor->getParametersWithTypes() : NO_PARAMETERS}))
    {
        Bindings own;
        for (size_t i = 0; i < function.genericTypeParameters.size(); ++i)
        {
            own[classDef.getGenericParameters()[i].name] = function.genericTypeParameters[i];
        }
        function.returnType = typeOf(own);
    }

    DiamondCallee::Bindings DiamondCallee::typeArguments(const Bindings& inferred) const
    {
        Bindings found;
        for (size_t i = 0; i < function.genericTypeParameters.size(); ++i)
        {
            const std::string& typeParameter = function.genericTypeParameters[i];
            const auto said = inferred.find(typeParameter);
            const std::string type = said == inferred.end() ? "" : asTypeArgument(typeParameter, said->second);
            if (!type.empty())
            {
                found[classDef.getGenericParameters()[i].name] = type;
            }
        }
        return found;
    }

    std::string DiamondCallee::asTypeArgument(const std::string& typeParameter, const std::string& type) const
    {
        if (types::DiamondSpelling::isIn(type))
        {
            return "";
        }
        if (!types::NullableSpelling::isPrimitive(type))
        {
            return type;
        }
        // An `int[]` for a `T[]` is no `Int[]`.
        const auto& parameters = function.parameterTypes;
        const bool isElement = std::any_of(parameters.begin(), parameters.end(), [&](const std::string& parameter) {
            return TypeConversionUtils::hasArraySuffix(TypeConversionUtils::stripNullable(parameter)) &&
                TypeConversionUtils::arrayElementTypeName(parameter) == typeParameter;
        });
        const auto catalog = environment.getTypeCatalog();
        const std::string box = catalog && !isElement ? catalog->getBoxClassName(type) : "";
        return !box.empty() && environment.findClass(box) ? box : "";
    }

    std::string DiamondCallee::typeOf(const Bindings& typeArguments) const
    {
        std::string written;
        for (const auto& parameter : classDef.getGenericParameters())
        {
            const auto argument = typeArguments.find(parameter.name);
            if (argument == typeArguments.end())
            {
                return types::DiamondSpelling::of(classDef.getName());
            }
            written += (written.empty() ? "" : ",") + argument->second;
        }
        return classDef.getName() + "<" + written + ">";
    }
}
