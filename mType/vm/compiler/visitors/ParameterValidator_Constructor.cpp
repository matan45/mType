#include "ParameterValidator.hpp"
#include <cstddef>
#include "ArrayLiteralRetype.hpp"
#include "ConditionalBranches.hpp"
#include "ElementRead.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/NullableSpelling.hpp"
#include "../types/NullFlowPreview.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

// Constructor argument validation, split from ParameterValidator.cpp to keep
// both files under the 500-line limit (MYT-602 added the array branch).
namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    void ParameterValidator::rejectConstructorArgument(size_t position, const std::string& expected,
                                                       const std::string& actual,
                                                       const ast::SourceLocation& location) const
    {
        throw errors::TypeException("Constructor parameter " + std::to_string(position) + " expects " + expected +
                                        " but got " + actual + ctx.typeValidator.typeParameterNote(expected, actual),
                                    location);
    }

    void ParameterValidator::validateConstructorParameters(const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
                                                          const runtimeTypes::klass::ConstructorDefinition* constructor,
                                                          const ast::SourceLocation& location,
                                                          const std::unordered_map<std::string, std::string>& genericTypeBindings,
                                                          const std::unordered_set<std::string>* classTypeParameters)
    {
        if (!constructor)
        {
            return; // No validation if constructor not found
        }
        const auto& params = constructor->getParametersWithTypes();
        types::NullFlowPreview flow(&ctx.nullNarrowing, ctx.typeInference);
        for (size_t i = 0; i < arguments.size(); ++i)
        {
            const ConstructorParameter parameter{i + 1, params[i].second, genericTypeBindings, classTypeParameters};
            ConditionalBranches::forEach(ctx, arguments[i].get(), location, [&](ast::ASTNode* value, const auto& place) {
                validateConstructorArgument(parameter, value, place);
            });
            flow.evaluate(arguments[i].get());
        }
    }

    void ParameterValidator::validateConstructorArgument(const ConstructorParameter& parameter, ast::ASTNode* argument,
                                                         const ast::SourceLocation& location)
    {
        const value::ValueType argType = ctx.typeInference.inferExpressionType(argument);
        // Null safety, with the class's type parameters bound: `T x` of a
        // `Holder<Apple?>` takes null (MYT-727).
        const std::string boundType = parameter.bind(parameter.type.toString());
        // MYT-749: so does a `T` that may stand for such a type, one of the code
        // being compiled or one that nothing binds, as for a method parameter.
        const bool takesNull = TypeConversionUtils::isNullableType(boundType) ||
            typeParamInScopeMayBeNullable(ctx, boundType) ||
            isTypeParameterName(boundType, parameter.classTypeParameters);
        ElementRead::setTakesNull(argument, takesNull);
        if (!takesNull && ctx.typeInference.inferExpressionNullable(argument))
        {
            throw errors::TypeException(
                "Cannot pass nullable value to non-nullable constructor parameter " +
                    std::to_string(parameter.position) + ". Parameter type is '" + boundType + "', use " +
                    types::NullableSpelling::of(boundType) + " to allow null.",
                location);
        }
        // A type that is not known, and null, which fits every nullable
        // parameter, an array (`Apple[]?`) too.
        if (argType == value::ValueType::VOID || dynamic_cast<ast::NullNode*>(argument))
        {
            return;
        }

        const bool isObjectArray = argType == value::ValueType::OBJECT &&
            TypeConversionUtils::hasArraySuffix(ctx.typeInference.inferExpressionClassName(argument));
        const auto basicType = parameter.type.basicType;
        if (parameter.type.isArray() && (argType == value::ValueType::ARRAY || isObjectArray))
        {
            validateConstructorArray(parameter, argument, location);
        }
        else if ((basicType == value::ValueType::OBJECT || basicType == value::ValueType::ARRAY) &&
                 parameter.type.className.has_value())
        {
            validateConstructorObject(parameter, argument, argType, location);
        }
        else
        {
            validateConstructorPrimitive(parameter, argument, argType, location);
        }
    }

    // MYT-602: array parameters (built with ParameterType::forArray, no class
    // name) follow the assignment rule; any array used to match.
    void ParameterValidator::validateConstructorArray(const ConstructorParameter& parameter, ast::ASTNode* argument,
                                                      const ast::SourceLocation& location)
    {
        const std::string expected = parameter.bind(parameter.type.getArrayTypeName());
        if (auto mismatch = mismatchedArrayArgument(ctx, argument, expected, parameter.classTypeParameters, location))
        {
            rejectConstructorArgument(parameter.position, expected, *mismatch, location);
        }
    }

    void ParameterValidator::validateConstructorObject(const ConstructorParameter& parameter, ast::ASTNode* argument,
                                                       value::ValueType argType, const ast::SourceLocation& location)
    {
        // "TypeToken<T>" -> "TypeToken<Int>" when T=Int.
        std::string expected = parameter.type.className.value();
        if (!parameter.bindings.empty())
        {
            expected = TypeConversionUtils::stripNullable(parameter.bind(expected));
        }
        // Skip generic type parameters that weren't resolved
        if (isTypeParameterName(expected, parameter.classTypeParameters))
        {
            return;
        }
        if (argType != value::ValueType::OBJECT && argType != value::ValueType::ARRAY)
        {
            // PHASE 4: only a box class takes a primitive (auto-boxing).
            if (!TypeConversionUtils::isBoxClassFor(argType, expected) &&
                !ctx.typeInference.givesBoxFor(argument, expected))
            {
                rejectConstructorArgument(parameter.position, expected,
                                          TypeConversionUtils::getTypeDisplayName(argType), location);
            }
            return;
        }
        const std::string className = ctx.typeInference.inferExpressionClassName(argument);
        // MYT-600: the shared assignability rule (type arguments too).
        if (!className.empty() && expected != "object" &&
            normalizeTypeString(className) != normalizeTypeString(expected) &&
            ctx.typeValidator.classifyObjectAssignment(expected, className, parameter.classTypeParameters) !=
                types::TypeValidator::ObjectAssignability::Ok)
        {
            rejectConstructorArgument(parameter.position, expected, className, location);
        }
    }

    void ParameterValidator::validateConstructorPrimitive(const ConstructorParameter& parameter, ast::ASTNode* argument,
                                                          value::ValueType argType, const ast::SourceLocation& location)
    {
        const value::ValueType expected = parameter.type.basicType;
        // A box is unboxed for it (MYT-721), as for a method parameter.
        const bool unboxes = argType == value::ValueType::OBJECT &&
            TypeConversionUtils::isBoxClassFor(expected, ctx.typeInference.inferExpressionClassName(argument));
        // MYT-610: the shared rule (int -> float widening).
        if (!unboxes && !TypeConversionUtils::canImplicitlyConvert(argType, expected))
        {
            rejectConstructorArgument(parameter.position, TypeConversionUtils::getTypeDisplayName(expected),
                           TypeConversionUtils::getTypeDisplayName(argType), location);
        }
    }

    std::string ParameterValidator::ConstructorParameter::bind(const std::string& typeName) const
    {
        return ::types::TypeSubstitutionService().resolveGenericType(typeName, bindings);
    }
}
