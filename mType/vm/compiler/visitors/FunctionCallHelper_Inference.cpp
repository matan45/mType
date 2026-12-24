#include "FunctionCallHelper.hpp"
#include "FunctionArgumentCheck.hpp"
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
    // The messages name the function as it is written: the metadata of an
    // overload has a mangled name ("f/Bx<Num>", "Cls::m/T$static").
    types::TypeArgumentInference::Bindings FunctionCallHelper::explicitTypeArguments(
        const ast::FunctionCallNode& node, const bytecode::BytecodeProgram::FunctionMetadata& function) const
    {
        const auto& typeArguments = node.getGenericTypeArguments();
        const auto& typeParameters = function.genericTypeParameters;
        if (typeArguments.size() != typeParameters.size())
        {
            throw errors::TypeException(
                "Function '" + node.getFunctionName() + "' expects " + std::to_string(typeParameters.size()) +
                " type argument(s) but got " + std::to_string(typeArguments.size()),
                node.getLocation());
        }
        types::TypeArgumentInference::Bindings bindings;
        for (size_t i = 0; i < typeParameters.size(); ++i)
        {
            bindings[typeParameters[i]] = typeArguments[i];
        }
        return bindings;
    }

    // The arguments bind a type parameter first, then what the call is used for.
    types::TypeArgumentInference::Bindings FunctionCallHelper::inferredTypeArguments(
        const ast::FunctionCallNode& node, const bytecode::BytecodeProgram::FunctionMetadata& function)
    {
        std::vector<std::string> argumentTypes;
        for (const auto& argument : node.getArguments())
        {
            argumentTypes.push_back(ctx.typeInference.argumentTypeName(argument.get()));
        }
        auto bindings = types::TypeArgumentInference::fromArguments(function, argumentTypes, node.getLocation());
        inferFromReturnType(&function, bindings, node.getLocation());

        std::string unbound;
        for (const auto& typeParameter : function.genericTypeParameters)
        {
            if (!bindings.contains(typeParameter))
            {
                unbound += (unbound.empty() ? "'" : ", '") + typeParameter + "'";
            }
        }
        if (!unbound.empty())
        {
            throw errors::TypeException("Cannot infer type parameter(s) " + unbound + " for function '" +
                                            node.getFunctionName() + "'. Provide explicit type arguments like '" +
                                            node.getFunctionName() + "<Type>(...)'",
                                        node.getLocation());
        }
        return bindings;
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
            // The `T x` of a call `id<Apple?>(null)` is an `Apple?`.
            const std::string type = ctx.resolveGenericType(funcMetadata->parameterTypes[i]);
            const bool nullable = (i < funcMetadata->parameterNullable.size() && funcMetadata->parameterNullable[i]) ||
                ::types::TypeConversionUtils::isNullableType(type);
            const FunctionArgumentCheck check(ctx, {functionName, i + 1, ::types::TypeConversionUtils::stripNullable(type),
                                                    nullable, calleeTypeParameters});
            check.require(arguments[i].get(), node->getLocation());
        }
    }
}
