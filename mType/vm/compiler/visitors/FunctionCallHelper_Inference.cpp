#include "FunctionCallHelper.hpp"
#include "ArrayLiteralRetype.hpp"
#include "../types/NullableSpelling.hpp"
#include "ParameterValidator.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include <cstddef>
#include <cstdint>
#include "../../../errors/TypeException.hpp"
#include "../../../errors/EnvironmentException.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../types/GenericPatternAnalyzer.hpp"
#include <optional>

namespace vm::compiler::visitors
{
    void FunctionCallHelper::inferFromArguments(
        const bytecode::BytecodeProgram::FunctionMetadata* funcMetadata,
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
        std::unordered_map<std::string, std::string>& typeBindings,
        const ast::SourceLocation& location
    )
    {
        if (!funcMetadata || funcMetadata->genericTypeParameters.empty())
        {
            return;
        }

        const auto& genericTypeParams = funcMetadata->genericTypeParameters;

        // PHASE 3: pattern matching for nested generic inference.
        if (funcMetadata->hasNestedTypeParameters())
        {
            std::unordered_set<std::string> declaredTypeParams(
                genericTypeParams.begin(),
                genericTypeParams.end()
            );

            std::vector<std::string> argumentTypes;
            for (const auto& arg : arguments)
            {
                std::string argType = inferTypeFromArgument(arg.get());
                argumentTypes.push_back(argType);
            }

            types::GenericPatternAnalyzer analyzer;
            std::unordered_map<std::string, std::string> patternBindings =
                analyzer.inferTypeBindings(
                    funcMetadata->parameterTypes,
                    argumentTypes,
                    declaredTypeParams,
                    location
                );

            for (const auto& [param, type] : patternBindings)
            {
                auto it = typeBindings.find(param);
                if (it == typeBindings.end())
                {
                    typeBindings[param] = type;
                }
                else if (it->second != type)
                {
                    throw errors::TypeException(
                        "Type parameter '" + param + "' inferred as both '" +
                        it->second + "' and '" + type + "'",
                        location
                    );
                }
            }
        }
        else
        {
            // Simple (non-nested) generic inference.
            for (const auto& typeParam : genericTypeParams)
            {
                std::optional<std::string> unifiedType;

                for (size_t i = 0; i < funcMetadata->parameterTypes.size(); ++i)
                {
                    const std::string& paramType = funcMetadata->parameterTypes[i];

                    if (paramType == typeParam && i < arguments.size())
                    {
                        std::string argType = inferTypeFromArgument(arguments[i].get());

                        if (!argType.empty())
                        {
                            if (!unifiedType.has_value())
                            {
                                unifiedType = argType;
                            }
                            else if (unifiedType.value() != argType)
                            {
                                throw errors::TypeException(
                                    "Type parameter '" + typeParam + "' cannot be both '" +
                                    unifiedType.value() + "' and '" + argType + "'",
                                    location
                                );
                            }
                        }
                    }
                }

                if (unifiedType.has_value())
                {
                    auto it = typeBindings.find(typeParam);
                    if (it == typeBindings.end())
                    {
                        typeBindings[typeParam] = unifiedType.value();
                    }
                    else if (it->second != unifiedType.value())
                    {
                        throw errors::TypeException(
                            "Type parameter '" + typeParam + "' inferred as both '" +
                            it->second + "' and '" + unifiedType.value() + "'",
                            location
                        );
                    }
                }
            }
        }
    }

    void FunctionCallHelper::inferFromReturnType(
        const bytecode::BytecodeProgram::FunctionMetadata* funcMetadata,
        std::unordered_map<std::string, std::string>& typeBindings,
        const ast::SourceLocation& location
    )
    {
        if (!ctx.hasExpectedTypeContext())
        {
            return;
        }

        if (!funcMetadata || funcMetadata->genericTypeParameters.empty())
        {
            return;
        }

        types::ExpectedTypeContext expectedCtx = ctx.getCurrentExpectedTypeContext();

        if (expectedCtx.expectedType != value::ValueType::OBJECT ||
            expectedCtx.expectedClassName.empty())
        {
            return;
        }

        const std::string& returnType = funcMetadata->returnType;

        std::unordered_set<std::string> declaredTypeParams;
        for (const auto& param : funcMetadata->genericTypeParameters)
        {
            declaredTypeParams.insert(param);
        }

        types::GenericPatternAnalyzer analyzer;
        std::vector<types::TypeBinding> returnBindings =
            analyzer.matchPattern(returnType, expectedCtx.expectedClassName, declaredTypeParams);

        for (const auto& binding : returnBindings)
        {
            auto it = typeBindings.find(binding.parameterName);
            if (it == typeBindings.end())
            {
                typeBindings[binding.parameterName] = binding.concreteType;
            }
            else if (it->second != binding.concreteType)
            {
                // MYT-282: arrays widen to Object (MYT-281). When the argument-side
                // binding is an array form ("int[]") and the return-context
                // binding is "Object", keep the more specific argument binding
                // instead of throwing a conflict — the array satisfies the Object
                // expectation by subtyping. Suffix-check (not substring): array
                // forms always end in "[]".
                auto endsWithArrayBrackets = [](const std::string& s) {
                    return s.size() >= 2 &&
                           s.compare(s.size() - 2, 2, "[]") == 0;
                };
                const bool argIsArray = endsWithArrayBrackets(it->second);
                const bool ctxIsArray = endsWithArrayBrackets(binding.concreteType);
                if (binding.concreteType == "Object" && argIsArray)
                {
                    continue;
                }
                if (it->second == "Object" && ctxIsArray)
                {
                    typeBindings[binding.parameterName] = binding.concreteType;
                    continue;
                }
                // MYT-602: a primitive argument is auto-boxed into its Box
                // class: `Box::create(true)` for a `Box<Bool>` binds T = Bool.
                const auto catalog = ctx.env->getTypeCatalog();
                if (catalog && !it->second.empty() && catalog->getBoxClassName(it->second) == binding.concreteType)
                {
                    typeBindings[binding.parameterName] = binding.concreteType;
                    continue;
                }

                throw errors::TypeException(
                    "Type parameter '" + binding.parameterName +
                    "' inferred as '" + it->second + "' from arguments " +
                    "but expected type suggests '" + binding.concreteType + "'",
                    location
                );
            }
        }
    }

    std::string FunctionCallHelper::resolveStaticCallMetadataName(ast::FunctionCallNode* node,
                                                                  const std::string& functionName)
    {
        std::string qualified = functionName;
        if (qualified.rfind("this::", 0) == 0 && ctx.currentClassNode)
        {
            qualified = ctx.currentClassNode->getClassName() + qualified.substr(4);
        }
        // MYT-610: the method is after the LAST `::` (`A::B::m` names `m`
        // on `A::B`), as for static fields.
        const size_t scope = qualified.rfind("::");
        const std::string className = qualified.substr(0, scope);
        const std::string methodName = qualified.substr(scope + 2);
        auto classDef = ctx.env->findClass(className);
        if (!classDef)
        {
            return functionName;
        }

        return overloadResolver->resolveStaticMethodOverload(
            className, methodName, node->getArguments(), node->getLocation(), node->getGenericTypeArguments());
    }

    void FunctionCallHelper::validateFunctionParameters(ast::FunctionCallNode* node, const std::string& functionName,
                                                        const std::string& resolvedFunctionName,
                                                        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments)
    {
        // MYT-602: static calls (`Cls::m(x)`) are checked like method calls,
        // against the resolved overload. They used to skip every check.
        if (functionName.find("::") != std::string::npos)
        {
            ParameterValidator(ctx).validateMethodParameters(functionName, resolvedFunctionName,
                                                             arguments, node->getLocation());
            return;
        }

        // MYT-602: an overloaded call is checked against the overload that
        // resolution picked (its mangled name). The bare name holds whichever
        // overload registered last, so only skip when no overload was picked
        // (inside a class, or when the explicit-type-argument filter found
        // none and resolution fell back to the bare name).
        auto funcRegistry = ctx.env->getFunctionRegistry();
        if (funcRegistry && resolvedFunctionName == functionName &&
            funcRegistry->getAllFunctionOverloads(functionName).size() > 1)
        {
            return;
        }

        const auto* funcMetadata = ctx.typeInference.calledFunction(resolvedFunctionName, arguments.size());
        if (!funcMetadata)
        {
            return;
        }

        // Native functions handle their own parameter checking at runtime.
        if (funcMetadata->isNative)
        {
            return;
        }

        if (funcMetadata->parameterCount != arguments.size())
        {
            throw errors::EnvironmentException(
                "Function '" + functionName + "' expects " +
                std::to_string(funcMetadata->parameterCount) +
                " parameter(s) but got " + std::to_string(arguments.size()),
                node->getLocation()
            );
        }

        if (funcMetadata->parameterTypes.empty())
        {
            return;
        }

        // The callee's own type parameters can survive substitution; they are
        // never concrete type arguments.
        const std::unordered_set<std::string> calleeTypeParameters(
            funcMetadata->genericTypeParameters.begin(), funcMetadata->genericTypeParameters.end());

        for (size_t i = 0; i < arguments.size(); ++i)
        {
            std::string expectedType = funcMetadata->parameterTypes[i];

            expectedType = ctx.resolveGenericType(expectedType);

            value::ValueType argType = ctx.typeInference.inferExpressionType(arguments[i].get());

            // Skip if type inference failed (expression is void or unknown).
            const bool argIsNullable = ctx.typeInference.inferExpressionNullable(arguments[i].get());
            if (argType == value::ValueType::VOID && !argIsNullable)
            {
                continue;
            }

            // Null-safety: reject nullable values passed to non-nullable parameters.
            // The `T x` of a call `id<Apple?>(null)` is an `Apple?`.
            const bool expectedIsNullable =
                (i < funcMetadata->parameterNullable.size() && funcMetadata->parameterNullable[i]) ||
                ::types::TypeConversionUtils::isNullableType(expectedType);
            expectedType = ::types::TypeConversionUtils::stripNullable(expectedType);
            if (!expectedIsNullable)
            {
                // Not a class that is called `A`.
                const bool isGenericParam = ::types::TypeConversionUtils::isGenericTypeParameter(expectedType) &&
                    !ctx.env->findClass(expectedType) && !ctx.env->findInterface(expectedType);
                if (!isGenericParam && argIsNullable)
                {
                    throw errors::TypeException(
                        "Cannot pass nullable value to non-nullable parameter " + std::to_string(i + 1) +
                        " of '" + functionName + "'. Parameter type is '" + expectedType +
                        "', use " + types::NullableSpelling::of(expectedType) + " to allow null.",
                        node->getLocation()
                    );
                }
            }

            if (argType == value::ValueType::VOID)
            {
                continue;
            }
            std::string argTypeStr = ::types::TypeConversionUtils::getTypeDisplayName(argType);

            if (expectedType != "int" && expectedType != "float" &&
                expectedType != "string" && expectedType != "bool" &&
                expectedType != "void")
            {
                bool expectedIsArray = (::types::TypeConversionUtils::hasArraySuffix(expectedType) ||
                                       expectedType.find("Array<") == 0);
                if (expectedIsArray && argType == value::ValueType::ARRAY)
                {
                    // MYT-602: same rule as an assignment (it used to accept any array).
                    if (auto mismatch = mismatchedArrayArgument(ctx, arguments[i].get(), expectedType,
                                                                &calleeTypeParameters, node->getLocation()))
                    {
                        throw errors::TypeException(
                            "Function '" + functionName + "' parameter " + std::to_string(i + 1) +
                            " expects " + expectedType + " but got " + *mismatch,
                            node->getLocation()
                        );
                    }
                    continue;
                }

                // MYT-281: arrays widen to `Object` as the universal heap-typed slot.
                if (expectedType == "Object" && argType == value::ValueType::ARRAY)
                {
                    continue;
                }

                if (argType != value::ValueType::OBJECT)
                {
                    if (!dynamic_cast<ast::NullNode*>(arguments[i].get()))
                    {
                        // PHASE 4: allow primitive literals for Box types (auto-boxing).
                        bool canAutoBox = false;
                        if ((expectedType == "Int" && argType == value::ValueType::INT) ||
                            (expectedType == "Float" && argType == value::ValueType::FLOAT) ||
                            (expectedType == "Bool" && argType == value::ValueType::BOOL) ||
                            (expectedType == "String" && argType == value::ValueType::STRING))
                        {
                            canAutoBox = true;
                        }

                        if (!canAutoBox)
                        {
                            throw errors::TypeException(
                                "Function '" + functionName + "' parameter " + std::to_string(i + 1) +
                                " expects " + expectedType + " but got " + argTypeStr,
                                node->getLocation()
                            );
                        }
                    }
                }
                else if (expectedType != "object")
                {
                    std::string argClassName = ctx.typeInference.inferExpressionClassName(arguments[i].get());

                    // MYT-600: the shared assignability rule. A generic argument
                    // of the parameter's own class used to be accepted without
                    // comparing type arguments ("validates at runtime").
                    if (!argClassName.empty() && !dynamic_cast<ast::NullNode*>(arguments[i].get()) &&
                        ctx.typeValidator.classifyObjectAssignment(expectedType, argClassName, &calleeTypeParameters) !=
                            types::TypeValidator::ObjectAssignability::Ok)
                    {
                        throw errors::TypeException(
                            "Function '" + functionName + "' parameter " + std::to_string(i + 1) +
                            " expects " + expectedType + " but got " + argClassName,
                            node->getLocation()
                        );
                    }
                }
            }
            // Primitive types: exact match except int->float widening (MYT-610:
            // the shared rule, TypeConversionUtils::canImplicitlyConvert).
            else if (expectedType != argTypeStr)
            {
                // A box is unboxed for it (MYT-721), as for a method parameter.
                const value::ValueType expectedPrimitive =
                    ::types::TypeConversionUtils::stringToValueType(expectedType);
                if (argType == value::ValueType::OBJECT &&
                    ::types::TypeConversionUtils::isBoxClassFor(
                        expectedPrimitive, ctx.typeInference.inferExpressionClassName(arguments[i].get())))
                {
                    continue;
                }
                if (!::types::TypeConversionUtils::canImplicitlyConvert(
                        ::types::TypeConversionUtils::stringToValueType(argTypeStr),
                        ::types::TypeConversionUtils::stringToValueType(expectedType)))
                {
                    throw errors::TypeException(
                        "Function '" + functionName + "' parameter " + std::to_string(i + 1) +
                        " expects " + expectedType + " but got " + argTypeStr,
                        node->getLocation()
                    );
                }
            }
        }
    }
}
