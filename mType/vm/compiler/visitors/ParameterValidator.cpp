#include "ParameterValidator.hpp"
#include <cstddef>
#include "GenericScopeHelper.hpp"
#include "ArrayLiteralRetype.hpp"
#include "NullableValueCheck.hpp"
#include "../types/NullableSpelling.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../errors/EnvironmentException.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::visitors
{
    ParameterValidator::ParameterValidator(CompilerContext& context)
        : ctx(context)
    {
    }

    const bytecode::BytecodeProgram::FunctionMetadata* ParameterValidator::resolveMethodMetadata(const std::string& qualifiedName)
    {
        // Try to find method metadata - first try with full qualified name
        const auto* methodMetadata = ctx.program.getFunction(qualifiedName);

        // If not found and qualified name contains generics, try stripping them
        // For example: "Container<Bool>::add" -> "Container::add"
        if (!methodMetadata && qualifiedName.find('<') != std::string::npos)
        {
            // Extract base class name without generic parameters
            size_t genericStart = qualifiedName.find('<');
            size_t methodSeparator = qualifiedName.find("::");

            if (genericStart < methodSeparator)
            {
                // Strip generics: "Container<Bool>::add" -> "Container::add"
                std::string baseClassName = qualifiedName.substr(0, genericStart);
                std::string methodPart = qualifiedName.substr(methodSeparator);
                std::string baseQualifiedName = baseClassName + methodPart;

                methodMetadata = ctx.program.getFunction(baseQualifiedName);
            }
        }

        return methodMetadata;
    }

    void ParameterValidator::validateParameterCount(const std::string& methodName,
                                                   const bytecode::BytecodeProgram::FunctionMetadata* methodMetadata,
                                                   size_t argumentCount, const ast::SourceLocation& location)
    {
        // For instance methods, parameterCount includes 'this', so subtract 1
        // For static methods, parameterCount is just the declared parameters
        size_t expectedParamCount = methodMetadata->parameterCount;
        if (!methodMetadata->isStatic && expectedParamCount > 0)
        {
            expectedParamCount -= 1; // Exclude 'this' from count
        }

        // Check parameter count
        if (expectedParamCount != argumentCount)
        {
            throw errors::EnvironmentException(
                "Method '" + methodName + "' expects " +
                std::to_string(expectedParamCount) +
                " parameter(s) but got " + std::to_string(argumentCount),
                location
            );
        }
    }

    std::string ParameterValidator::normalizeTypeString(const std::string& typeStr)
    {
        // Normalize type strings by removing spaces around commas and angle brackets
        // This ensures "HashMap<Int, String>" matches "HashMap<Int,String>"
        std::string normalized;
        normalized.reserve(typeStr.size());

        for (size_t i = 0; i < typeStr.length(); ++i)
        {
            char c = typeStr[i];

            // Skip spaces after commas and angle brackets
            if (c == ' ')
            {
                if (i > 0 && (typeStr[i - 1] == ',' || typeStr[i - 1] == '<'))
                {
                    continue; // Skip space after comma or <
                }
                if (i + 1 < typeStr.length() && typeStr[i + 1] == '>')
                {
                    continue; // Skip space before >
                }
            }

            normalized += c;
        }

        return normalized;
    }

    bool ParameterValidator::isTypeParameterName(const std::string& typeName,
                                                 const std::unordered_set<std::string>* calleeTypeParameters) const
    {
        if (calleeTypeParameters && calleeTypeParameters->count(typeName))
        {
            return true;
        }
        return typeName.length() == 1 && std::isupper(static_cast<unsigned char>(typeName[0])) &&
               !ctx.env->findClass(typeName);
    }

    bool ParameterValidator::validateGenericParameter(const std::string& methodName, const std::string& expectedType,
                                                      value::ValueType argType, const std::string& argTypeStr,
                                                      size_t paramIndex, const ast::SourceLocation& location,
                                                      const std::unordered_set<std::string>* calleeTypeParameters)
    {
        // For unresolved generic type parameters (like K, V, T, E). MYT-608:
        // by declaration, not by spelling: a two-letter class parameter like
        // `Bx` used to be taken for one, so its arguments went unchecked.
        if (!isTypeParameterName(expectedType, calleeTypeParameters))
        {
            return false; // Not a generic parameter
        }

        // If we can't infer the argument type (VOID), skip validation
        // This happens when accessing generic fields like current.data where data is of type T
        if (argType == value::ValueType::VOID)
        {
            return true; // Can't validate, rely on runtime
        }

        // Generic parameters represent OBJECT types (since primitives can't be generic type arguments)
        // So if argType is a primitive (and not VOID/NULL), this is an error
        if (argType != value::ValueType::OBJECT && argType != value::ValueType::NULL_TYPE)
        {
            throw errors::TypeException(
                "Method '" + methodName + "' parameter " + std::to_string(paramIndex + 1) +
                " expects an object type (generic parameter " + expectedType + ") but got primitive type " + argTypeStr +
                ". Cannot pass primitive types to generic parameters.",
                location
            );
        }
        // For OBJECT types, we can't validate the exact class without resolving the generic,
        // so we allow it and rely on runtime validation
        return true;
    }

    void ParameterValidator::validateSingleParameterType(const std::string& methodName, size_t paramIndex,
                                                         const std::string& expectedType, ast::ASTNode* argument,
                                                         const ast::SourceLocation& location,
                                                         bool isNullable,
                                                         const std::unordered_set<std::string>* calleeTypeParameters)
    {
        // Resolve generic type parameters if present
        std::string resolvedExpectedType = ctx.resolveGenericType(expectedType);
        // MYT-727: `T x` of a `Holder<Apple?>` takes null.
        const bool takesNull = isNullable || ::types::TypeConversionUtils::isNullableType(resolvedExpectedType);

        // Strip nullable suffix for type compatibility checks
        // Non-nullable values are always assignable to nullable parameters
        resolvedExpectedType = ::types::TypeConversionUtils::stripNullable(resolvedExpectedType);

        // Infer argument type early for validation checks
        value::ValueType argType = ctx.typeInference.inferExpressionType(argument);
        std::string argTypeStr = ::types::TypeConversionUtils::getTypeDisplayName(argType);

        // MYT-602: an argument of unknown type (e.g. an untyped lambda
        // parameter) is not checked, as for free functions.
        const bool nullBranch = NullableValueCheck::isNullBranchIntoPrimitive(argument, resolvedExpectedType);
        if (argType == value::ValueType::VOID && !nullBranch)
        {
            return;
        }

        // Handle generic type parameters (T, K, V, E, etc.)
        if (validateGenericParameter(methodName, resolvedExpectedType, argType, argTypeStr, paramIndex, location,
                                     calleeTypeParameters))
        {
            return;
        }

        // Null safety enforcement: reject nullable values passed to non-nullable parameters
        if (!takesNull)
        {
            bool argIsNullable = nullBranch || ctx.typeInference.inferExpressionNullable(argument);
            if (argIsNullable)
            {
                throw errors::TypeException(
                    "Cannot pass nullable value to non-nullable parameter " + std::to_string(paramIndex + 1) +
                    " of '" + methodName + "'. Parameter type is '" + resolvedExpectedType +
                    "', use " + types::NullableSpelling::of(resolvedExpectedType) + " to allow null.",
                    location
                );
            }
        }

        // Array parameters (T[], E[], Array<T>, int[], Num[], ...).
        if (resolvedExpectedType == "Array" || resolvedExpectedType.find("Array<") == 0 ||
            ::types::TypeConversionUtils::hasArraySuffix(resolvedExpectedType))
        {
            // Object arrays (Int[], String[]) can be typed OBJECT, not ARRAY.
            std::string argClassName = ctx.typeInference.inferExpressionClassName(argument);
            if (argType == value::ValueType::ARRAY ||
                (argType == value::ValueType::OBJECT && ::types::TypeConversionUtils::hasArraySuffix(argClassName)))
            {
                // MYT-602: same rule as an assignment (it used to accept any array).
                if (auto mismatch = mismatchedArrayArgument(ctx, argument, resolvedExpectedType,
                                                            calleeTypeParameters, location))
                {
                    throw errors::TypeException(
                        "Method '" + methodName + "' parameter " + std::to_string(paramIndex + 1) +
                        " expects " + resolvedExpectedType + " but got " + *mismatch,
                        location
                    );
                }
                return;
            }
        }

        // Check if expected type is a primitive
        bool isPrimitive = (resolvedExpectedType == "int" || resolvedExpectedType == "float" ||
            resolvedExpectedType == "string" || resolvedExpectedType == "bool" ||
            resolvedExpectedType == "void");

        if (isPrimitive)
        {
            // MYT-610: exact match or int -> float widening, the rule function
            // and constructor arguments use (TypeConversionUtils::
            // canImplicitlyConvert); the call site emits the INT_TO_FLOAT.
            // Methods used to require an exact match.
            const value::ValueType expectedPrimitive =
                ::types::TypeConversionUtils::stringToValueType(resolvedExpectedType);
            // MYT-649: an object argument must be the parameter's box (the
            // call site unboxes it: BoxUnboxing); any object used to pass.
            const bool boxArgument = argType == value::ValueType::OBJECT &&
                ::types::TypeConversionUtils::isBoxClassFor(
                    expectedPrimitive, ctx.typeInference.inferExpressionClassName(argument));
            if (!boxArgument &&
                !::types::TypeConversionUtils::canImplicitlyConvert(argType, expectedPrimitive))
            {
                if (!dynamic_cast<ast::NullNode*>(argument))
                {
                    throw errors::TypeException(
                        "Method '" + methodName + "' parameter " + std::to_string(paramIndex + 1) +
                        " expects " + resolvedExpectedType + " but got " + argTypeStr,
                        location
                    );
                }
            }
        }
        else
        {
            // MYT-281: arrays widen to `Object` as the universal heap-typed
            // slot. The type checker for variable assignment already permits
            // this; method parameter validation needs the same allowance so
            // `List<Object>::add(int[])` and similar method calls compile.
            if (resolvedExpectedType == "Object" && argType == value::ValueType::ARRAY)
            {
                return;
            }

            // Expected type is an object/class
            if (argType != value::ValueType::OBJECT)
            {
                if (!dynamic_cast<ast::NullNode*>(argument))
                {
                    // Check if auto-boxing can handle this (primitive -> boxed type)
                    bool canAutoBox = false;
                    if ((resolvedExpectedType == "Int" && argType == value::ValueType::INT) ||
                        (resolvedExpectedType == "Float" && argType == value::ValueType::FLOAT) ||
                        (resolvedExpectedType == "Bool" && argType == value::ValueType::BOOL) ||
                        (resolvedExpectedType == "String" && argType == value::ValueType::STRING))
                    {
                        canAutoBox = true;
                    }

                    if (!canAutoBox)
                    {
                        throw errors::TypeException(
                            "Method '" + methodName + "' parameter " + std::to_string(paramIndex + 1) +
                            " expects " + resolvedExpectedType + " but got " + argTypeStr,
                            location
                        );
                    }
                }
            }
            else if (resolvedExpectedType != "object")
            {
                // For objects, check class name compatibility
                std::string argClassName = ctx.typeInference.inferExpressionClassName(argument);
                if (!argClassName.empty())
                {
                    // Normalize both type strings to handle whitespace differences
                    std::string normalizedExpected = normalizeTypeString(resolvedExpectedType);
                    std::string normalizedArg = normalizeTypeString(argClassName);

                    if (normalizedArg != normalizedExpected)
                    {
                        // PHASE 4: Allow generic type parameters to pass validation
                        // If argClassName is a single uppercase letter (T, E, K, V, R, etc.), it's likely a generic type parameter
                        // These will be bound to concrete types at call time, so allow them through.
                        // MYT-534: so is any type parameter declared in scope, whatever
                        // its spelling (Item, Elem, T1); the bound is checked at instantiation.
                        // MYT-608: a two-letter argument class (`Bx`) is a class,
                        // not a type parameter.
                        bool isGenericTypeParameter = isTypeParameterName(argClassName, nullptr) ||
                                                      isTypeParamInScope(ctx,
                                                          ::types::TypeConversionUtils::stripNullable(argClassName));

                        // MYT-600: the shared assignability rule. An argument of the
                        // parameter's own class used to be accepted without comparing
                        // its type arguments ("validated at runtime").
                        if (!isGenericTypeParameter &&
                            ctx.typeValidator.classifyObjectAssignment(resolvedExpectedType, argClassName,
                                                                       calleeTypeParameters) !=
                                types::TypeValidator::ObjectAssignability::Ok)
                        {
                            throw errors::TypeException(
                                "Method '" + methodName + "' parameter " + std::to_string(paramIndex + 1) +
                                " expects " + resolvedExpectedType + " but got " + argClassName,
                                location
                            );
                        }
                    }
                }
            }
        }
    }

    void ParameterValidator::validateMethodParameters(
        const std::string& methodName,
        const std::string& qualifiedName,
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
        const ast::SourceLocation& location)
    {
        // Resolve method metadata
        const auto* methodMetadata = resolveMethodMetadata(qualifiedName);

        // MYT-613: a method this program has no function metadata for (one of
        // a class loaded from a library, an abstract method) is checked
        // against its class definition's declared signature. Such calls were
        // not checked at all.
        if (!methodMetadata)
        {
            methodMetadata = ctx.typeInference.classMethodSignature(qualifiedName, arguments.size());
        }

        // Skip validation if method not found (could be native)
        if (!methodMetadata || methodMetadata->isNative)
        {
            return;
        }

        // Validate parameter count
        validateParameterCount(methodName, methodMetadata, arguments.size(), location);

        const std::unordered_set<std::string> calleeTypeParameters =
            collectCalleeTypeParameters(methodMetadata, qualifiedName);

        // For instance methods, parameterTypes[0] is 'this', so we skip it
        size_t parameterTypeOffset = (!methodMetadata->isStatic && !methodMetadata->parameterTypes.empty()) ? 1 : 0;

        // Validate parameter types
        if (methodMetadata->parameterTypes.size() <= parameterTypeOffset)
        {
            return; // No actual parameters to validate (only 'this' or empty)
        }

        for (size_t i = 0; i < arguments.size(); ++i)
        {
            // Make sure we don't go out of bounds
            if (i + parameterTypeOffset >= methodMetadata->parameterTypes.size())
            {
                break;
            }

            std::string expectedType = methodMetadata->parameterTypes[i + parameterTypeOffset];
            bool paramNullable = (i + parameterTypeOffset < methodMetadata->parameterNullable.size())
                                 ? methodMetadata->parameterNullable[i + parameterTypeOffset] : false;
            validateSingleParameterType(methodName, i, expectedType, arguments[i].get(), location, paramNullable,
                                        &calleeTypeParameters);
        }
    }

    std::unordered_set<std::string> ParameterValidator::collectCalleeTypeParameters(
        const bytecode::BytecodeProgram::FunctionMetadata* methodMetadata,
        const std::string& qualifiedName) const
    {
        // MYT-600: the method's own type parameters and those of its class and
        // ancestors. Bindings only substitute the innermost scope, so these
        // names can reach the comparison unsubstituted; they are never
        // concrete type arguments.
        std::unordered_set<std::string> names(methodMetadata->genericTypeParameters.begin(),
                                              methodMetadata->genericTypeParameters.end());
        const std::string className = ::types::TypeConversionUtils::extractBaseTypeName(
            qualifiedName.substr(0, qualifiedName.find("::")));
        for (auto cls = ctx.env->findClass(className); cls; cls = cls->getParentClass())
        {
            for (const auto& param : cls->getGenericParameters())
            {
                names.insert(param.name);
            }
        }
        return names;
    }
}
