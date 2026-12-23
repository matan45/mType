#include "ParameterValidator.hpp"
#include <cstddef>
#include "ArrayLiteralRetype.hpp"
#include "NullableValueCheck.hpp"
#include "../types/NullableSpelling.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

// Constructor argument validation, split from ParameterValidator.cpp to keep
// both files under the 500-line limit (MYT-602 added the array branch).
namespace vm::compiler::visitors
{
    namespace
    {
        // MYT-721: a `T` parameter whose type argument is nullable takes null:
        // `super(null)` in a class that `extends Base<Item?>`.
        bool boundToNullable(const value::ParameterType& parameter,
                             const std::unordered_map<std::string, std::string>& bindings)
        {
            const auto bound = parameter.isClass() ? bindings.find(parameter.getClassName()) : bindings.end();
            return bound != bindings.end() && ::types::TypeConversionUtils::isNullableType(bound->second);
        }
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

        // Create service for generic type substitution
        ::types::TypeSubstitutionService service;

        const auto& params = constructor->getParametersWithTypes();
        for (size_t i = 0; i < arguments.size(); ++i)
        {
            const auto& paramType = params[i].second;
            value::ValueType argType = ctx.typeInference.inferExpressionType(arguments[i].get());

            // Skip validation if we can't infer the type
            const bool nullBranch =
                NullableValueCheck::isNullBranchIntoPrimitive(arguments[i].get(), paramType.toString());
            if (argType == value::ValueType::VOID && !nullBranch)
            {
                continue;
            }

            // Null safety enforcement for constructor parameters
            if (!paramType.nullable && !boundToNullable(paramType, genericTypeBindings))
            {
                if (nullBranch || ctx.typeInference.inferExpressionNullable(arguments[i].get()))
                {
                    std::string expectedTypeStr = paramType.toString();
                    throw errors::TypeException(
                        "Cannot pass nullable value to non-nullable constructor parameter " +
                        std::to_string(i + 1) + ". Parameter type is '" + expectedTypeStr +
                        "', use " + types::NullableSpelling::of(expectedTypeStr) + " to allow null.",
                        location
                    );
                }
            }

            // MYT-602: array parameters (built with ParameterType::forArray,
            // no class name) follow the assignment rule; they used to fall
            // into the primitive branch below, where any array matched.
            if (paramType.isArray() &&
                (argType == value::ValueType::ARRAY ||
                 (argType == value::ValueType::OBJECT &&
                  ::types::TypeConversionUtils::hasArraySuffix(
                      ctx.typeInference.inferExpressionClassName(arguments[i].get())))))
            {
                std::string expectedArray = paramType.getArrayTypeName();
                if (!genericTypeBindings.empty())
                {
                    expectedArray = service.resolveGenericType(expectedArray, genericTypeBindings);
                }
                if (auto mismatch = mismatchedArrayArgument(ctx, arguments[i].get(), expectedArray,
                                                            classTypeParameters, location))
                {
                    throw errors::TypeException(
                        "Constructor parameter " + std::to_string(i + 1) +
                        " expects " + expectedArray + " but got " + *mismatch,
                        location
                    );
                }
                continue;
            }

            // For object types and array types, check class names
            if ((paramType.basicType == value::ValueType::OBJECT || paramType.basicType == value::ValueType::ARRAY)
                && paramType.className.has_value())
            {
                std::string expectedClass = paramType.className.value();

                // Resolve generic type parameters using the bindings
                // This transforms "TypeToken<T>" -> "TypeToken<Int>" when T=Int
                if (!genericTypeBindings.empty())
                {
                    expectedClass = service.resolveGenericType(expectedClass, genericTypeBindings);
                }

                // Skip generic type parameters (single uppercase letters) that weren't resolved
                if (::types::TypeConversionUtils::isGenericTypeParameter(expectedClass))
                {
                    continue;
                }

                if (argType != value::ValueType::OBJECT && argType != value::ValueType::ARRAY)
                {
                    // Allow null
                    if (!dynamic_cast<ast::NullNode*>(arguments[i].get()))
                    {
                        // PHASE 4: Allow primitive literals for Box types (auto-boxing)
                        bool canAutoBox = false;
                        if ((expectedClass == "Int" && argType == value::ValueType::INT) ||
                            (expectedClass == "Float" && argType == value::ValueType::FLOAT) ||
                            (expectedClass == "Bool" && argType == value::ValueType::BOOL) ||
                            (expectedClass == "String" && argType == value::ValueType::STRING))
                        {
                            canAutoBox = true;
                        }

                        if (!canAutoBox)
                        {
                            std::string argTypeStr = ::types::TypeConversionUtils::getTypeDisplayName(argType);
                            throw errors::TypeException(
                                "Constructor parameter " + std::to_string(i + 1) +
                                " expects " + expectedClass + " but got " + argTypeStr,
                                location
                            );
                        }
                    }
                }
                else
                {
                    // Check class name match
                    std::string argClassName = ctx.typeInference.inferExpressionClassName(arguments[i].get());
                    if (!argClassName.empty() && expectedClass != "object")
                    {
                        // Normalize both type strings to handle whitespace differences
                        std::string normalizedExpected = normalizeTypeString(expectedClass);
                        std::string normalizedArg = normalizeTypeString(argClassName);

                        if (normalizedArg != normalizedExpected)
                        {
                            // MYT-600: the shared assignability rule (type arguments too).
                            if (ctx.typeValidator.classifyObjectAssignment(expectedClass, argClassName,
                                                                           classTypeParameters) !=
                                types::TypeValidator::ObjectAssignability::Ok)
                            {
                                if (!dynamic_cast<ast::NullNode*>(arguments[i].get()))
                                {
                                    throw errors::TypeException(
                                        "Constructor parameter " + std::to_string(i + 1) +
                                        " expects " + expectedClass + " but got " + argClassName,
                                        location
                                    );
                                }
                            }
                        }
                    }
                }
            }
            // For primitive types
            else
            {
                std::string expectedTypeStr = ::types::TypeConversionUtils::getTypeDisplayName(paramType.basicType);
                std::string argTypeStr = ::types::TypeConversionUtils::getTypeDisplayName(argType);

                // A box is unboxed for it (MYT-721), as for a method parameter.
                const bool unboxes = argType == value::ValueType::OBJECT &&
                    ::types::TypeConversionUtils::isBoxClassFor(
                        paramType.basicType, ctx.typeInference.inferExpressionClassName(arguments[i].get()));
                if (paramType.basicType != argType && !unboxes)
                {
                    // MYT-610: the shared rule (int -> float widening).
                    if (!::types::TypeConversionUtils::canImplicitlyConvert(argType, paramType.basicType))
                    {
                        throw errors::TypeException(
                            "Constructor parameter " + std::to_string(i + 1) +
                            " expects " + expectedTypeStr + " but got " + argTypeStr,
                            location
                        );
                    }
                }
            }
        }
    }
}
