#include "GenericBoundChecker.hpp"
#include <algorithm>
#include <cstddef>
#include "../../../ast/GenericTypeParameter.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    namespace
    {
        using ::types::TypeConversionUtils;

        // The form two types are compared in: no `?`, no space after ','.
        std::string comparable(const std::string& type)
        {
            return TypeConversionUtils::canonicalTypeName(
                TypeConversionUtils::eraseNullableArguments(TypeConversionUtils::stripNullable(type)));
        }
    }

    GenericBoundChecker::GenericBoundChecker(const environment::Environment& environment)
        : environment(environment), projector(environment)
    {
    }

    std::optional<TypeArgumentViolation> GenericBoundChecker::check(const std::string& type, const Scope& scope) const
    {
        const std::string element = TypeConversionUtils::arrayElementTypeName(type);
        const auto arguments = substitution.extractTypeArguments(element);
        if (arguments.empty())
        {
            return std::nullopt;
        }
        if (auto violation = checkArguments(element, arguments, scope))
        {
            return violation;
        }
        for (const auto& argument : arguments)
        {
            if (auto violation = check(argument, scope))
            {
                return violation;
            }
        }
        return std::nullopt;
    }

    std::optional<TypeArgumentViolation> GenericBoundChecker::checkParent(const std::string& type,
                                                                          const Scope& scope) const
    {
        const bool hasArguments = type.find('<') != std::string::npos;
        const auto* parameters = !hasArguments && scope.count(type) == 0 ? parametersOf(type) : nullptr;
        if (parameters && !parameters->empty())
        {
            return wrongCount(type, parameters->size(), 0);
        }
        return check(type, scope);
    }

    std::optional<std::string> GenericBoundChecker::unknownName(const std::string& type, const Scope& scope) const
    {
        static const std::unordered_set<std::string> builtIn{"Object", "Promise", "Array",  "int",   "float",
                                                             "bool",   "string",  "object", "void"};
        for (const auto& name : TypeConversionUtils::typeIdentifiers(type))
        {
            if (scope.count(name) == 0 && builtIn.count(name) == 0 && !parametersOf(name))
            {
                return name;
            }
        }
        return std::nullopt;
    }

    std::optional<TypeArgumentViolation> GenericBoundChecker::checkArguments(
        const std::string& type, const std::vector<std::string>& arguments, const Scope& scope) const
    {
        const std::string baseName = substitution.extractBaseTypeName(type);
        const auto* parameters = scope.count(baseName) == 0 ? parametersOf(baseName) : nullptr;
        if (!parameters)
        {
            return std::nullopt; // unknown type
        }
        const auto bindings = projector.bindParameters(baseName, arguments);
        if (!bindings)
        {
            return wrongCount(baseName, parameters->size(), arguments.size());
        }
        for (size_t i = 0; i < arguments.size(); ++i)
        {
            if (auto violation = checkBounds((*parameters)[i], arguments[i], "'" + type + "'", *bindings, scope))
            {
                return violation;
            }
        }
        return std::nullopt;
    }

    std::optional<TypeArgumentViolation> GenericBoundChecker::checkBounds(
        const ast::GenericTypeParameter& parameter, const std::string& argument, const std::string& owner,
        const Bindings& bindings, const Scope& scope) const
    {
        for (const auto& bound : parameter.constraints)
        {
            std::unordered_set<std::string> visited;
            if (!satisfies(argument, substitution.resolveGenericType(bound, bindings), scope, visited))
            {
                return TypeArgumentViolation{"Type argument '" + argument + "' of " + owner + " does not satisfy '" +
                                             parameter.name + " extends " + bound + "'"};
            }
        }
        return std::nullopt;
    }

    std::optional<TypeArgumentViolation> GenericBoundChecker::checkCall(
        const std::string& callee, const std::vector<ast::GenericTypeParameter>& parameters, Bindings bindings,
        const Scope& scope) const
    {
        const auto catalog = environment.getTypeCatalog();
        for (auto& [name, type] : bindings)
        {
            // `max(3, 4)` is a max<Int> to a bound.
            const std::string box = catalog ? catalog->getBoxClassName(type) : "";
            type = box.empty() ? type : box;
        }
        // Of `<A extends Box<R>, R>` with an unknown R, the bound says nothing.
        const auto namesUnknown = [&](const std::string& bound) {
            const auto names = TypeConversionUtils::typeIdentifiers(bound);
            return std::any_of(parameters.begin(), parameters.end(), [&](const auto& parameter) {
                return !bindings.contains(parameter.name) &&
                       std::find(names.begin(), names.end(), parameter.name) != names.end();
            });
        };
        for (ast::GenericTypeParameter parameter : parameters)
        {
            const auto argument = bindings.find(parameter.name);
            if (argument == bindings.end())
            {
                continue;
            }
            std::erase_if(parameter.constraints, namesUnknown);
            if (auto violation = checkBounds(parameter, argument->second, callee, bindings, scope))
            {
                return violation;
            }
        }
        return std::nullopt;
    }

    TypeArgumentViolation GenericBoundChecker::wrongCount(const std::string& baseName, size_t expected,
                                                          size_t provided) const
    {
        const std::string type = (environment.findClass(baseName) ? "Class '" : "Interface '") + baseName + "'";
        if (expected == 0)
        {
            return {type + " is not generic but used with type arguments"};
        }
        return {type + " expects " + std::to_string(expected) + " type argument(s) but " + std::to_string(provided) +
                " provided"};
    }

    const std::vector<ast::GenericTypeParameter>* GenericBoundChecker::parametersOf(const std::string& baseName) const
    {
        if (auto classDef = environment.findClass(baseName))
        {
            return &classDef->getGenericParameters();
        }
        auto interfaceDef = environment.findInterface(baseName);
        return interfaceDef ? &interfaceDef->getGenericParameters() : nullptr;
    }

    bool GenericBoundChecker::satisfies(const std::string& argument, const std::string& bound, const Scope& scope,
                                        std::unordered_set<std::string>& visited) const
    {
        const std::string actual = comparable(argument);
        const std::string expected = comparable(bound);
        const std::string expectedBase = substitution.extractBaseTypeName(expected);
        if (actual == expected || expectedBase == "Object")
        {
            return true;
        }
        if (auto parameter = scope.find(actual); parameter != scope.end())
        {
            if (!visited.insert(actual).second)
            {
                return false; // `T extends U, U extends T`
            }
            for (const auto& own : parameter->second)
            {
                if (satisfies(own, expected, scope, visited))
                {
                    return true;
                }
            }
            return false;
        }
        if (scope.count(expectedBase) == 0 && !parametersOf(expectedBase))
        {
            return true; // an unknown bound
        }
        if (TypeConversionUtils::hasArraySuffix(actual))
        {
            return false; // an array is only an Object
        }
        std::unordered_set<std::string> seen;
        const Reach reach = reaches(substitution.extractBaseTypeName(actual), expectedBase, seen);
        if (reach != Reach::Yes)
        {
            return reach == Reach::Unknown;
        }
        const auto projected = projector.project(actual, expectedBase);
        return !projected || substitution.extractTypeArguments(expected).empty() || comparable(*projected) == expected;
    }

    GenericBoundChecker::Reach GenericBoundChecker::reaches(const std::string& baseName, const std::string& targetBase,
                                                            std::unordered_set<std::string>& visited) const
    {
        if (baseName == targetBase)
        {
            return Reach::Yes;
        }
        if (!parametersOf(baseName))
        {
            // A box class extends nothing. When it is not imported, only its
            // interfaces are unknown.
            const bool isNoParent = TypeConversionUtils::isBoxClass(baseName) && environment.findClass(targetBase);
            return isNoParent ? Reach::No : Reach::Unknown;
        }
        Reach result = Reach::No;
        if (!visited.insert(baseName).second)
        {
            return result;
        }
        for (const auto& supertype : projector.substitutedSupertypes(baseName, {}))
        {
            const Reach step = reaches(substitution.extractBaseTypeName(supertype), targetBase, visited);
            if (step == Reach::Yes)
            {
                return step;
            }
            if (step == Reach::Unknown)
            {
                result = step;
            }
        }
        return result;
    }
}
