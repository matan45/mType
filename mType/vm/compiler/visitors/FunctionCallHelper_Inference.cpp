#include "FunctionCallHelper.hpp"
#include "FunctionArgumentCheck.hpp"
#include "ParameterValidator.hpp"
#include "../types/NullFlowPreview.hpp"
#include <cstddef>
#include <cstdint>
#include "../../../errors/TypeException.hpp"
#include "../../../errors/EnvironmentException.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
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

    void FunctionCallHelper::requireArity(const ast::FunctionCallNode& node,
                                          const bytecode::BytecodeProgram::FunctionMetadata& function)
    {
        if (function.parameterCount != node.getArgumentCount())
        {
            throw errors::EnvironmentException("Function '" + node.getFunctionName() + "' expects " +
                                                   std::to_string(function.parameterCount) + " parameter(s) but got " +
                                                   std::to_string(node.getArgumentCount()),
                                               node.getLocation());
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
        // What a native takes is known for a built-in function (BuiltinSignatures).
        if (!funcMetadata || (funcMetadata->isNative && funcMetadata->parameterCount == 0))
        {
            return;
        }

        requireArity(*node, *funcMetadata);
        if (funcMetadata->parameterTypes.empty())
        {
            return;
        }

        types::NullFlowPreview flow(&ctx.nullNarrowing, ctx.typeInference);
        for (size_t i = 0; i < arguments.size(); ++i)
        {
            // The `T x` of a call `id<Apple?>(null)` is an `Apple?`.
            const std::string type = ctx.resolveGenericType(funcMetadata->parameterTypes[i]);
            const bool nullable = (i < funcMetadata->parameterNullable.size() && funcMetadata->parameterNullable[i]) ||
                ::types::TypeConversionUtils::isNullableType(type);
            const FunctionArgumentCheck check(
                ctx, {functionName, i + 1, ::types::TypeConversionUtils::stripNullable(type), nullable});
            check.require(arguments[i].get(), node->getLocation());
            flow.evaluate(arguments[i].get());
        }
    }
}
