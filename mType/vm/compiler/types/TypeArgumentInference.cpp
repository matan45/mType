#include "TypeArgumentInference.hpp"
#include <algorithm>
#include <cstddef>
#include <unordered_set>
#include "ConditionalType.hpp"
#include "GenericPatternAnalyzer.hpp"
#include "SupertypeProjector.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;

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
            nested.push_back(declared.contains(pattern) ? "" : projectedTo(pattern, argumentTypes[i]));
        }
        const Bindings exact =
            GenericPatternAnalyzer().inferTypeBindings(function.parameterTypes, nested, declared, location);

        Bindings bindings = exact;
        for (size_t i = 0; i < count; ++i)
        {
            const std::string& pattern = function.parameterTypes[i];
            const std::string& type = argumentTypes[i];
            if (!declared.contains(pattern) || type.empty() || exact.contains(pattern))
            {
                continue;
            }
            const auto [bound, isNew] = bindings.try_emplace(pattern, type);
            const std::string common = isNew ? type : commonType(bound->second, type);
            if (common.empty())
            {
                throw errors::TypeException("Type parameter '" + pattern + "' cannot be both '" + bound->second +
                                                "' and '" + type + "'",
                                            location);
            }
            bound->second = common;
        }
        return bindings;
    }

    void TypeArgumentInference::applyExpectedType(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                                  const std::string& expectedType, Bindings& bindings,
                                                  const errors::SourceLocation& location) const
    {
        const std::unordered_set<std::string> declared(function.genericTypeParameters.begin(),
                                                       function.genericTypeParameters.end());
        // `Dog? d = find();` of `function <T> find(): T?` is a `find<Dog>()`.
        const std::string wanted = TypeConversionUtils::stripNullable(expectedType);
        const std::string result = TypeConversionUtils::stripNullable(function.returnType);
        const std::string seen = SupertypeProjector(environment)
                                     .project(result, TypeConversionUtils::extractBaseTypeName(wanted))
                                     .value_or(result);
        std::vector<TypeBinding> conflicts;
        for (const auto& binding : GenericPatternAnalyzer().matchPattern(seen, wanted, declared))
        {
            const auto [bound, isNew] = bindings.try_emplace(binding.parameterName, binding.concreteType);
            if (isNew || bound->second == binding.concreteType)
            {
                continue;
            }
            // MYT-602: `Box::create(true)` for a `Box<Bool>`.
            if (isBoxOf(binding.concreteType, bound->second))
            {
                bound->second = binding.concreteType;
                continue;
            }
            conflicts.push_back(binding);
        }
        if (conflicts.empty() ||
            fits(expectedType, ::types::TypeSubstitutionService().resolveGenericType(function.returnType, bindings)))
        {
            return;
        }
        const TypeBinding& conflict = conflicts.front();
        throw errors::TypeException("Type parameter '" + conflict.parameterName + "' inferred as '" +
                                        bindings[conflict.parameterName] + "' from arguments but expected type suggests '" +
                                        conflict.concreteType + "'",
                                    location);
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
            names += (names.empty() ? "'" : ", '") + typeParameter + "'";
        }
        return errors::TypeException("Cannot infer type parameter(s) " + names + " for " + kind + " '" + name +
                                         "'. Provide explicit type arguments like '" + name + "<Type>(...)'",
                                     location);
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
        if (left == right || isBoxOf(left, right))
        {
            return left;
        }
        if (isBoxOf(right, left))
        {
            return right;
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

    bool TypeArgumentInference::isBoxOf(const std::string& box, const std::string& primitive) const
    {
        const auto catalog = environment.getTypeCatalog();
        return catalog && !primitive.empty() && catalog->getBoxClassName(primitive) == box;
    }
}
