#include "CandidateBounds.hpp"
#include <algorithm>
#include <cstddef>
#include "../registration/TypeParameterFacts.hpp"
#include "../types/TypeParameterRename.hpp"
#include "../types/TypeValidator.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::overload
{
    namespace
    {
        // The name of an argument's type; "" when it says nothing about a type
        // parameter: null, a lambda, `[]`, a type that is not known.
        std::string nameOf(value::ParameterType argument, const environment::Environment& environment)
        {
            const bool isReference =
                argument.basicType == value::ValueType::OBJECT || argument.basicType == value::ValueType::ARRAY;
            const bool isNamed = argument.className || argument.interfaceName || argument.arrayElementTypeName;
            const bool isEmptyLiteral = argument.literalElements && argument.literalElements->empty();
            if (argument.basicType == value::ValueType::NULL_TYPE || argument.lambdaParameterCount || isEmptyLiteral ||
                (isReference && !isNamed))
            {
                return "";
            }
            argument.nullable = false;
            const std::string name = ::types::TypeConversionUtils::stripNullable(argument.toString());
            // `[1]` is built as the `Int[]` that a `T[]` asks for.
            const std::string element =
                argument.literalElements ? ::types::TypeConversionUtils::arrayElementTypeName(name) : "";
            const auto catalog = environment.getTypeCatalog();
            const std::string box = catalog && !element.empty() ? catalog->getBoxClassName(element) : "";
            return box.empty() ? name : box + name.substr(element.size());
        }
    }

    CandidateBounds::CandidateBounds(const environment::Environment& environment,
                                     const types::TypeValidator& validator)
        : environment(environment)
        , validator(validator)
    {
    }

    bool CandidateBounds::hasBounds(const std::vector<ast::GenericTypeParameter>& typeParameters)
    {
        return std::any_of(typeParameters.begin(), typeParameters.end(),
                           [](const auto& parameter) { return parameter.hasConstraints(); });
    }

    std::optional<std::string> CandidateBounds::violation(const Candidate& candidate,
                                                          const std::vector<value::ParameterType>& argumentTypes,
                                                          const std::vector<std::string>& typeArguments) const
    {
        const Callee callee = seenByCaller(candidate);
        const auto& names = callee.genericTypeParameters;
        std::vector<Bindings> given;
        if (typeArguments.empty())
        {
            given = inferred(callee, argumentTypes);
        }
        else if (typeArguments.size() == names.size())  // else the call is refused for their number
        {
            given.emplace_back();
            for (size_t i = 0; i < names.size(); ++i)
            {
                given.back()[names[i]] = typeArguments[i];
            }
        }
        const auto parameters = registration::recordedTypeParameters(names, callee.genericTypeParameterBounds);
        const types::GenericBoundChecker checker(environment);
        for (const Bindings& bindings : given)
        {
            std::vector<std::string> types;
            for (const auto& [name, type] : bindings)
            {
                types.push_back(type);
            }
            for (const auto& bounds : callee.genericTypeParameterBounds)
            {
                types.insert(types.end(), bounds.begin(), bounds.end());
            }
            if (const auto violation =
                    checker.checkCall(candidate.name, parameters, bindings, scopeOf(std::move(types))))
            {
                return types::TypeParameterRename::undo(violation->message);
            }
        }
        return std::nullopt;
    }

    CandidateBounds::Callee CandidateBounds::seenByCaller(const Candidate& candidate)
    {
        auto names = candidate.bindings;
        for (const auto& parameter : candidate.typeParameters)
        {
            names[parameter.name] = types::TypeParameterRename::apply(parameter.name);
        }
        const ::types::TypeSubstitutionService substitution;
        Callee callee;
        for (const auto& parameter : candidate.typeParameters)
        {
            callee.genericTypeParameters.push_back(names[parameter.name]);
            auto& bounds = callee.genericTypeParameterBounds.emplace_back();
            for (const std::string& bound : parameter.constraints)
            {
                bounds.push_back(substitution.resolveGenericType(bound, names));
            }
        }
        for (const auto& [name, type] : candidate.parameters)
        {
            callee.parameterTypes.push_back(OverloadResolver::boundParameter(type, names).toString());
        }
        return callee;
    }

    std::vector<CandidateBounds::Bindings> CandidateBounds::inferred(
        const Callee& callee, const std::vector<value::ParameterType>& argumentTypes) const
    {
        const types::TypeArgumentInference inference(environment, validator);
        const auto from = [&](const std::vector<std::string>& types) -> std::optional<Bindings> {
            try
            {
                return inference.fromArguments(callee, types, {});
            }
            catch (const errors::TypeException&)
            {
                return std::nullopt;
            }
        };
        std::vector<std::string> types;
        for (const auto& argument : argumentTypes)
        {
            types.push_back(nameOf(argument, environment));
        }
        if (const auto all = from(types))
        {
            return {*all};
        }
        std::vector<Bindings> alone;
        for (size_t i = 0; i < types.size(); ++i)
        {
            std::vector<std::string> only(types.size());
            only[i] = types[i];
            if (const auto bindings = from(only))
            {
                alone.push_back(*bindings);
            }
        }
        return alone;
    }

    types::GenericBoundChecker::Scope CandidateBounds::scopeOf(std::vector<std::string> types) const
    {
        types::GenericBoundChecker::Scope scope;
        for (size_t i = 0; i < types.size(); ++i)
        {
            for (const std::string& name : ::types::TypeConversionUtils::typeIdentifiers(types[i]))
            {
                if (validator.isTypeParameterInScope(name) && !scope.contains(name))
                {
                    const auto bounds = validator.boundsOfTypeParameter(name);
                    types.insert(types.end(), bounds.begin(), bounds.end());
                    scope.emplace(name, bounds);
                }
            }
        }
        return scope;
    }
}
