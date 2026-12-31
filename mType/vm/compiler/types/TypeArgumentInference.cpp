#include "TypeArgumentInference.hpp"
#include <algorithm>
#include <cstddef>
#include <unordered_set>
#include "ConditionalType.hpp"
#include "DiamondSpelling.hpp"
#include "GenericPatternAnalyzer.hpp"
#include "SupertypeProjector.hpp"
#include "TypeParameterRename.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;

    namespace
    {
        // Whether `type` is a `List<T>` or a `T[]`, not `T` itself.
        bool isPartOf(const std::string& type, const std::string& typeParameter)
        {
            const auto names = TypeConversionUtils::typeIdentifiers(type);
            return TypeConversionUtils::stripNullable(type) != typeParameter &&
                std::find(names.begin(), names.end(), typeParameter) != names.end();
        }
    }

    TypeArgumentInference::TypeArgumentInference(const environment::Environment& environment,
                                                 const TypeValidator& validator)
        : environment(environment)
        , validator(validator)
    {
    }

    TypeArgumentInference::Bindings TypeArgumentInference::fromArguments(
        const bytecode::BytecodeProgram::FunctionMetadata& function, const std::vector<std::string>& argumentTypes,
        const errors::SourceLocation& location) const
    {
        const std::unordered_set<std::string> declared(function.genericTypeParameters.begin(),
                                                       function.genericTypeParameters.end());
        const size_t count = std::min(function.parameterTypes.size(), argumentTypes.size());
        std::vector<std::string> nested;
        for (size_t i = 0; i < count; ++i)
        {
            const std::string& pattern = function.parameterTypes[i];
            nested.push_back(declared.contains(TypeConversionUtils::stripNullable(pattern))
                                 ? "" : projectedTo(pattern, argumentTypes[i]));
        }
        const Bindings exact =
            GenericPatternAnalyzer().inferTypeBindings(function.parameterTypes, nested, declared, location);

        Bindings bindings = exact;
        for (size_t i = 0; i < count; ++i)
        {
            const std::string pattern = TypeConversionUtils::stripNullable(function.parameterTypes[i]);
            const std::string type = TypeConversionUtils::stripNullable(argumentTypes[i]);
            if (!declared.contains(pattern) || type.empty() || type == "null" || exact.contains(pattern))
            {
                continue;
            }
            const auto [bound, isNew] = bindings.try_emplace(pattern, type);
            const std::string common = isNew ? type : commonType(bound->second, type);
            if (common.empty())
            {
                throw errors::TypeException("Type parameter '" + TypeParameterRename::undo(pattern) +
                                                "' cannot be both '" + bound->second + "' and '" + type + "'",
                                            location);
            }
            bound->second = common;
        }
        widenToOwnBounds(function, exact, bindings);
        boxNullable(function, bindings);
        return bindings;
    }

    void TypeArgumentInference::widenToOwnBounds(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                                 const Bindings& exact, Bindings& bindings) const
    {
        const auto& bounds = function.genericTypeParameterBounds;
        for (size_t i = 0; i < function.genericTypeParameters.size() && i < bounds.size(); ++i)
        {
            const std::string& name = function.genericTypeParameters[i];
            const auto inferred = bindings.find(name);
            if (inferred == bindings.end() || exact.contains(name))
            {
                continue;
            }
            for (const std::string& bound : bounds[i])
            {
                const std::string seen = projectedTo(bound, inferred->second);
                for (const auto& binding : GenericPatternAnalyzer().matchPattern(bound, seen, {name}))
                {
                    if (fits(binding.concreteType, inferred->second))
                    {
                        inferred->second = binding.concreteType;
                    }
                }
            }
        }
    }

    void TypeArgumentInference::boxNullable(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                            Bindings& bindings) const
    {
        const auto useBox = [&](const std::string& type) {
            const auto bound = bindings.find(TypeConversionUtils::stripNullable(type));
            const std::string box = bound != bindings.end() ? loadedBox(bound->second) : "";
            if (!box.empty())
            {
                bound->second = box;
            }
        };
        for (size_t i = 0; i < function.parameterTypes.size(); ++i)
        {
            // The `?` is in the name, or beside it.
            if (TypeConversionUtils::isNullableType(function.parameterTypes[i]) ||
                (i < function.parameterNullable.size() && function.parameterNullable[i]))
            {
                useBox(function.parameterTypes[i]);
            }
        }
        if (TypeConversionUtils::isNullableType(function.returnType))
        {
            useBox(function.returnType);
        }
    }

    TypeArgumentInference::Bindings TypeArgumentInference::applyExpectedType(
        const Result& result, const std::string& expectedType, Bindings& bindings,
        const errors::SourceLocation& location) const
    {
        const std::unordered_set<std::string> declared(result.typeParameters.begin(), result.typeParameters.end());
        const std::string wanted = TypeConversionUtils::stripNullable(expectedType);
        const std::string seen = seenAs(wanted, result);
        Bindings expected;
        std::vector<TypeBinding> conflicts;
        for (const auto& binding : GenericPatternAnalyzer().matchPattern(seen, wanted, declared))
        {
            expected.emplace(binding.parameterName, binding.concreteType);
            const auto [bound, isNew] = bindings.try_emplace(binding.parameterName, binding.concreteType);
            if (isNew || bound->second == binding.concreteType)
            {
                continue;
            }
            // MYT-602: `Box::create(true)` for a `Box<Bool>`, or for a `Box<Bool?>`.
            const std::string concrete = TypeConversionUtils::stripNullable(binding.concreteType);
            if (isBoxOf(concrete, bound->second))
            {
                bound->second = concrete;
                continue;
            }
            // `Box<List<Int>> b = box(new ArrayList<>());`
            if (DiamondSpelling::isIn(bound->second) && fits(binding.concreteType, bound->second))
            {
                bound->second = binding.concreteType;
                continue;
            }
            // `Object o = id(5);`: an Int is one.
            const std::string box = seen == binding.parameterName ? loadedBox(bound->second) : "";
            if (!box.empty() && fits(wanted, box))
            {
                bound->second = box;
                continue;
            }
            conflicts.push_back(binding);
        }
        if (conflicts.empty() ||
            resultFits(expectedType, ::types::TypeSubstitutionService().resolveGenericType(result.type, bindings)))
        {
            return expected;
        }
        const TypeBinding& conflict = conflicts.front();
        throw errors::TypeException("Type parameter '" + TypeParameterRename::undo(conflict.parameterName) +
                                        "' inferred as '" + bindings[conflict.parameterName] +
                                        "' from arguments but expected type suggests '" + conflict.concreteType + "'",
                                    location);
    }

    TypeArgumentInference::Bindings TypeArgumentInference::saidByTarget(const Result& result,
                                                                        const std::string& target) const
    {
        const std::unordered_set<std::string> declared(result.typeParameters.begin(), result.typeParameters.end());
        const std::string wanted = TypeConversionUtils::stripNullable(target);
        Bindings said;
        for (const auto& binding : GenericPatternAnalyzer().matchPattern(seenAs(wanted, result), wanted, declared))
        {
            said.emplace(binding.parameterName, binding.concreteType);
        }
        return said;
    }

    std::string TypeArgumentInference::seenAs(const std::string& target, const Result& result) const
    {
        // `Dog? d = find();` of `function <T> find(): T?` is a `find<Dog>()`.
        const std::string given = TypeConversionUtils::stripNullable(result.type);
        return SupertypeProjector(environment)
            .project(given, TypeConversionUtils::extractBaseTypeName(target))
            .value_or(given);
    }

    std::string TypeArgumentInference::awaited(const std::string& returnType) const
    {
        if (!::types::BuiltinPromise::isNamedBy(returnType, &environment))
        {
            return returnType;
        }
        const auto held = ::types::TypeSubstitutionService().extractTypeArguments(
            TypeConversionUtils::stripNullable(returnType));
        return held.size() == 1 ? held.front() : returnType;
    }

    std::optional<size_t> TypeArgumentInference::admitNull(
        const bytecode::BytecodeProgram::FunctionMetadata& function, const std::vector<std::string>& argumentTypes,
        const Bindings& expected, Bindings& bindings) const
    {
        // `Box<Dog?> b = box(dog);` makes a Box<Dog?>.
        for (const auto& [typeParameter, wanted] : expected)
        {
            const auto bound = bindings.find(typeParameter);
            if (bound != bindings.end() && bound->second + "?" == wanted &&
                canBeNullable(function, argumentTypes, expected, typeParameter))
            {
                bound->second = wanted;
            }
        }

        std::optional<size_t> refused;
        for (size_t i = 0; i < function.parameterTypes.size() && i < argumentTypes.size(); ++i)
        {
            const std::string& pattern = function.parameterTypes[i];
            const bool takesNull = TypeConversionUtils::isNullableType(pattern) ||
                (i < function.parameterNullable.size() && function.parameterNullable[i]);
            const bool mayBeNull = argumentTypes[i] == "null" || TypeConversionUtils::isNullableType(argumentTypes[i]);
            const auto bound = bindings.find(pattern);
            // A type parameter of the caller may stand for a nullable type itself.
            if (takesNull || !mayBeNull || bound == bindings.end() ||
                TypeConversionUtils::isNullableType(bound->second) || validator.isTypeParameterInScope(bound->second))
            {
                continue;
            }
            const std::string type =
                ConditionalType::isPrimitive(bound->second) ? loadedBox(bound->second) : bound->second;
            if (!type.empty() && canBeNullable(function, argumentTypes, expected, pattern))
            {
                bound->second = type + "?";
            }
            else if (!refused)
            {
                refused = i;
            }
        }
        return refused;
    }

    bool TypeArgumentInference::canBeNullable(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                              const std::vector<std::string>& argumentTypes, const Bindings& expected,
                                              const std::string& typeParameter) const
    {
        if (isGivenExactly(function, argumentTypes, typeParameter))
        {
            return false;
        }
        const auto wanted = expected.find(typeParameter);
        if (wanted != expected.end() && isPartOf(function.returnType, typeParameter) &&
            !TypeConversionUtils::isNullableType(wanted->second))
        {
            return false;
        }
        return boundsAdmitNull(function, typeParameter);
    }

    bool TypeArgumentInference::isGivenExactly(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                               const std::vector<std::string>& argumentTypes,
                                               const std::string& typeParameter)
    {
        for (size_t i = 0; i < function.parameterTypes.size() && i < argumentTypes.size(); ++i)
        {
            if (!argumentTypes[i].empty() && isPartOf(function.parameterTypes[i], typeParameter))
            {
                return true;
            }
        }
        return false;
    }

    bool TypeArgumentInference::boundsAdmitNull(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                                const std::string& typeParameter)
    {
        const auto& names = function.genericTypeParameters;
        const size_t index = std::find(names.begin(), names.end(), typeParameter) - names.begin();
        const auto& bounds = function.genericTypeParameterBounds;
        return index >= bounds.size() || std::all_of(bounds[index].begin(), bounds[index].end(),
                                                     TypeConversionUtils::isNullableType);
    }

    std::vector<std::string> TypeArgumentInference::openIn(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                                           const Bindings& bindings)
    {
        std::vector<std::string> open;
        for (const std::string& typeParameter : function.genericTypeParameters)
        {
            if (!bindings.contains(typeParameter))
            {
                open.push_back(typeParameter);
            }
        }
        return open;
    }

    errors::TypeException TypeArgumentInference::notInferred(const std::vector<std::string>& typeParameters,
                                                             const std::string& kind, const std::string& name,
                                                             const errors::SourceLocation& location)
    {
        std::string names;
        for (const std::string& typeParameter : typeParameters)
        {
            names += (names.empty() ? "'" : ", '") + TypeParameterRename::undo(typeParameter) + "'";
        }
        return errors::TypeException("Cannot infer type parameter(s) " + names + " for " + kind + " '" + name +
                                         "'. Provide explicit type arguments like '" + name + "<Type>(...)'",
                                     location);
    }

    void TypeArgumentInference::requireShapes(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                              const std::vector<std::string>& argumentTypes,
                                              const std::vector<std::string>& open, const std::string& kind,
                                              const std::string& name, const errors::SourceLocation& location) const
    {
        const auto isOpen = [&open](const std::string& type) {
            return std::find(open.begin(), open.end(), type) != open.end();
        };
        for (size_t i = 0; i < argumentTypes.size() && i < function.parameterTypes.size(); ++i)
        {
            const std::string& argument = argumentTypes[i];
            const std::string parameter = TypeConversionUtils::stripNullable(function.parameterTypes[i]);
            const auto names = TypeConversionUtils::typeIdentifiers(parameter);
            if (argument.empty() || isOpen(parameter) || TypeConversionUtils::hasArraySuffix(parameter) ||
                std::none_of(names.begin(), names.end(), isOpen))
            {
                continue;
            }
            const bool takesNull = i < function.parameterNullable.size() && function.parameterNullable[i];
            const bool fits = argument == "null" ? takesNull
                : TypeConversionUtils::extractBaseTypeName(projectedTo(parameter, argument)) ==
                    TypeConversionUtils::extractBaseTypeName(parameter);
            if (!fits)
            {
                throw errors::TypeException((kind == "function" ? "Function '" : "Method '") + name + "' parameter " +
                                                std::to_string(i + 1) + " expects " +
                                                TypeParameterRename::undo(parameter) + " but got " + argument,
                                            location);
            }
        }
    }

    std::string TypeArgumentInference::projectedTo(const std::string& pattern, const std::string& type) const
    {
        if (type.empty() || TypeConversionUtils::hasArraySuffix(TypeConversionUtils::stripNullable(pattern)) ||
            TypeConversionUtils::hasArraySuffix(TypeConversionUtils::stripNullable(type)))
        {
            return type;
        }
        return SupertypeProjector(environment)
            .project(TypeConversionUtils::stripNullable(type),
                     TypeConversionUtils::extractBaseTypeName(TypeConversionUtils::stripNullable(pattern)))
            .value_or(type);
    }

    std::string TypeArgumentInference::commonType(const std::string& left, const std::string& right) const
    {
        // A `new Box<>()` becomes the `Box<Dog>` beside it.
        if (left == right || isBoxOf(left, right) || (DiamondSpelling::isIn(right) && fits(left, right)))
        {
            return left;
        }
        if (isBoxOf(right, left) || (DiamondSpelling::isIn(left) && fits(right, left)))
        {
            return right;
        }
        if ((left == "int" && right == "float") || (left == "float" && right == "int"))
        {
            return "float"; // as `c ? 1 : 2.5` and `[1, 2.5]` are
        }
        if (ConditionalType::isPrimitive(left) || ConditionalType::isPrimitive(right))
        {
            return "";
        }
        const auto common = ConditionalType(environment, validator).of({left}, {right});
        const bool isNamed = common.type == "Object" && (left == "Object" || right == "Object");
        return common.kind == ConditionalType::Kind::Known && (common.type != "Object" || isNamed) ? common.type : "";
    }

    bool TypeArgumentInference::fits(const std::string& target, const std::string& source) const
    {
        const std::string wanted = TypeConversionUtils::stripNullable(target);
        const std::string given = TypeConversionUtils::stripNullable(source);
        return !ConditionalType::isPrimitive(source) &&
               (wanted == "Object" || validator.classifyObjectAssignment(wanted, given) ==
                                          TypeValidator::ObjectAssignability::Ok);
    }

    bool TypeArgumentInference::resultFits(const std::string& target, const std::string& source) const
    {
        if (!ConditionalType::isPrimitive(source))
        {
            return fits(target, source);
        }
        // The place of the result decides about `int` to `float`; Object takes all.
        const std::string wanted = TypeConversionUtils::stripNullable(target);
        const std::string box = loadedBox(source);
        return wanted == "Object" || (source == "int" && isBoxOf(wanted, "float")) ||
            (!box.empty() && fits(wanted, box));
    }

    bool TypeArgumentInference::isBoxOf(const std::string& box, const std::string& primitive) const
    {
        const auto catalog = environment.getTypeCatalog();
        return catalog && !primitive.empty() && catalog->getBoxClassName(primitive) == box;
    }

    std::string TypeArgumentInference::loadedBox(const std::string& primitive) const
    {
        const auto catalog = environment.getTypeCatalog();
        const std::string box = catalog ? catalog->getBoxClassName(primitive) : "";
        return !box.empty() && environment.findClass(box) ? box : "";
    }
}
