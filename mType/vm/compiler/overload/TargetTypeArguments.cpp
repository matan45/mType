#include "TargetTypeArguments.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>
#include "CandidateBounds.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::overload
{
    using ::types::TypeConversionUtils;

    namespace
    {
        bool isUnknown(const value::ParameterType& argument)
        {
            const bool isNamed = argument.className || argument.interfaceName || argument.arrayElementTypeName;
            return argument.basicType == value::ValueType::VOID ||
                (argument.basicType == value::ValueType::OBJECT && !isNamed);
        }

        // A `Box<Dog>` is given for a `Box<Dog?>`, and the other way round.
        value::ParameterType withoutNullInside(value::ParameterType type)
        {
            for (auto* name : {&type.className, &type.interfaceName})
            {
                if (*name)
                {
                    *name = TypeConversionUtils::eraseNullableArguments(**name);
                }
            }
            return type;
        }
    }

    TargetTypeArguments::TargetTypeArguments(const environment::Environment& environment,
                                             OverloadResolver::Caller caller)
        : environment(environment)
        , caller(std::move(caller))
    {
    }

    std::optional<TargetTypeArguments::Bindings> TargetTypeArguments::of(
        const Function& callee, const std::string& resultType, const std::string& target,
        const Arguments& arguments) const
    {
        const types::TypeArgumentInference inference(environment, *caller.validator);
        const auto said = inference.saidByTarget({callee.genericTypeParameters, resultType}, target);
        const auto found = said.empty() ? std::nullopt : with(said, callee, arguments);
        const bool isTarget = found &&
            inference.resultFits(target, ::types::TypeSubstitutionService().resolveGenericType(resultType, *found));
        return isTarget ? found : std::nullopt;
    }

    std::optional<TargetTypeArguments::Bindings> TargetTypeArguments::with(
        const Bindings& given, const Function& callee, const Arguments& arguments) const
    {
        Bindings found;
        try
        {
            found = types::TypeArgumentInference(environment, *caller.validator)
                        .fromArguments(boundCallee(callee, given), arguments.names, {});
        }
        catch (const errors::TypeException&)
        {
            return std::nullopt;
        }
        found.insert(given.begin(), given.end());
        const bool isAllowed = fits(found, callee, arguments.types) &&
            CandidateBounds(environment, *caller.validator).allow(callee, found);
        return isAllowed ? std::make_optional(std::move(found)) : std::nullopt;
    }

    TargetTypeArguments::Function TargetTypeArguments::boundCallee(const Function& callee, const Bindings& given)
    {
        const ::types::TypeSubstitutionService substitution;
        Function bound;
        for (size_t i = 0; i < callee.genericTypeParameters.size(); ++i)
        {
            const std::string& typeParameter = callee.genericTypeParameters[i];
            if (given.contains(typeParameter))
            {
                continue;
            }
            bound.genericTypeParameters.push_back(typeParameter);
            auto& bounds = bound.genericTypeParameterBounds.emplace_back();
            if (i < callee.genericTypeParameterBounds.size())
            {
                for (const std::string& type : callee.genericTypeParameterBounds[i])
                {
                    bounds.push_back(substitution.resolveGenericType(type, given));
                }
            }
        }
        for (const std::string& type : callee.parameterTypes)
        {
            bound.parameterTypes.push_back(substitution.resolveGenericType(type, given));
        }
        bound.parameterNullable = callee.parameterNullable;
        bound.returnType = substitution.resolveGenericType(callee.returnType, given);
        return bound;
    }

    bool TargetTypeArguments::fits(const Bindings& bindings, const Function& callee,
                                   const std::vector<value::ParameterType>& argumentTypes) const
    {
        const auto left = types::TypeArgumentInference::openIn(callee, bindings);
        const OverloadResolver::TypeParameterNames open(left.begin(), left.end());
        for (size_t i = 0; i < argumentTypes.size() && i < callee.parameterTypes.size(); ++i)
        {
            const std::string& type = callee.parameterTypes[i];
            if (type.empty() || open.contains(TypeConversionUtils::stripNullable(type)))
            {
                continue;
            }
            auto parameter = OverloadResolver::typeNameToParameterType(TypeConversionUtils::stripNullable(type));
            parameter.nullable = TypeConversionUtils::isNullableType(type) ||
                (i < callee.parameterNullable.size() && callee.parameterNullable[i]);
            parameter = OverloadResolver::boundParameter(parameter, bindings, caller.mayBeNull);
            if (!isUnknown(argumentTypes[i]) && !takes(parameter, argumentTypes[i], open))
            {
                return false;
            }
        }
        return true;
    }

    bool TargetTypeArguments::takes(value::ParameterType parameter, value::ParameterType argument,
                                    const OverloadResolver::TypeParameterNames& open) const
    {
        if (argument.literalElements && parameter.isArray())
        {
            return takesElements(parameter, *argument.literalElements, open);
        }
        // The resolver takes a null literal for any object.
        argument.nullable = argument.nullable || argument.basicType == value::ValueType::NULL_TYPE;
        // One that is built for its parameter does not need that.
        const bool isBuilt = argument.typeForTarget != nullptr;
        if (!OverloadResolver::analyzeParameterConversion(isBuilt ? argument : withoutNullInside(argument),
                                                          isBuilt ? parameter : withoutNullInside(parameter),
                                                          environment, &open).isValid())
        {
            return false;
        }
        const auto isObject = [](const value::ParameterType& type) { return type.isClass() || type.isInterface(); };
        if (!isObject(parameter) || !isObject(argument))
        {
            return true;
        }
        // Overloads do not tell a `Fn<Dog>` from a `Fn<Animal>` when Fn is an interface.
        parameter.nullable = false;
        argument.nullable = false;
        const std::string target = parameter.toString();
        return caller.validator->classifyObjectAssignment(target, argument.toString(), &open) ==
                   types::TypeValidator::ObjectAssignability::Ok ||
            (argument.typeForTarget && !(*argument.typeForTarget)(target).empty());
    }

    bool TargetTypeArguments::takesElements(const value::ParameterType& array,
                                            const std::vector<value::ParameterType>& elements,
                                            const OverloadResolver::TypeParameterNames& open) const
    {
        const std::string type = array.getElementTypeName();
        auto parameter = OverloadResolver::boundParameter(
            OverloadResolver::typeNameToParameterType(TypeConversionUtils::stripNullable(type)), {});
        parameter.nullable = parameter.nullable || TypeConversionUtils::isNullableType(type);
        // A literal does not unbox its elements: `[new Int(1)]` is no int[].
        const auto isUnboxed = [&](const value::ParameterType& element) {
            return element.basicType == value::ValueType::OBJECT && parameter.basicType != value::ValueType::OBJECT;
        };
        return std::all_of(elements.begin(), elements.end(), [&](const value::ParameterType& element) {
            return isUnknown(element) || (!isUnboxed(element) && takes(parameter, element, open));
        });
    }
}
