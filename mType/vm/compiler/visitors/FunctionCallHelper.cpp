#include "FunctionCallHelper.hpp"
#include "CallTypeArguments.hpp"
#include "../types/UnqualifiedCallTarget.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../constants/CallConstants.hpp"
#include <cstddef>
#include <cstdint>
#include "GenericScopeHelper.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../bytecode/OpCode.hpp"
#include <utility>

namespace vm::compiler::visitors
{
    FunctionCallHelper::FunctionCallHelper(CompilerContext& context)
        : ctx(context)
        , overloadResolver(std::make_unique<overload::OverloadResolutionHelper>(context))
    {
    }

    bool FunctionCallHelper::isHashCodeOfThisInOwnHashCode(
        const std::string& functionName,
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments) const
    {
        if (functionName != "hashCode" || arguments.size() != 1 || !ctx.inInstanceMethod ||
            !ctx.currentMethodNode || ctx.currentMethodNode->getName() != "hashCode" ||
            ctx.currentMethodNode->getParameterCount() != 0)
        {
            return false;
        }
        auto* argument = dynamic_cast<ast::VariableNode*>(arguments[0].get());
        if (!argument || argument->getName() != "this")
        {
            return false;
        }
        // The program lists the natives too (BytecodeCompiler registers their
        // metadata); only a script function of that name means another call.
        const auto* function = ctx.program.getFunction("hashCode");
        return !function || function->isNative;
    }

    types::TypeArgumentInference::Bindings FunctionCallHelper::typeArgumentsOf(const ast::FunctionCallNode& node,
                                                                               const std::string& functionName) const
    {
        const auto* function = ctx.typeInference.calledFunction(functionName, node.getArgumentCount());
        if (!function)
        {
            return {};
        }
        if (function->genericTypeParameters.empty())
        {
            if (node.hasGenericTypeArguments())
            {
                throw errors::TypeException(
                    "Function '" + node.getFunctionName() + "' is not generic but generic type arguments were provided",
                    node.getLocation());
            }
            return {};
        }
        requireArity(node, *function);
        const CallTypeArguments::Call call{"function", node.getFunctionName(), node.getArguments(), node.getLocation()};
        auto bindings = node.hasGenericTypeArguments() ? explicitTypeArguments(node, *function)
                                                       : CallTypeArguments::infer(ctx, call, *function);
        CallTypeArguments::requireBounds(ctx, call, *function, bindings);
        return bindings;
    }

    void FunctionCallHelper::cacheReturnType(ast::FunctionCallNode* node, const std::string& resolvedFunctionName)
    {
        const auto* function = ctx.typeInference.calledFunction(resolvedFunctionName, node->getArgumentCount());
        if (function && function->returnType != "int" && function->returnType != "float" &&
            function->returnType != "string" && function->returnType != "bool" &&
            function->returnType != "void" && function->returnType != "object")
        {
            ctx.resolvedTypes[node] = ctx.resolveGenericType(function->returnType);
        }
    }

    value::Value FunctionCallHelper::compileFunctionCall(ast::FunctionCallNode* node)
    {
        std::string functionName = node->getFunctionName();
        const auto& arguments = node->getArguments();

        // MYT-630 (item 2): inside a class's own zero-argument hashCode(),
        // `hashCode(this)` is the object's hash without that method (its
        // fields' hash). The native would run the method again.
        if (isHashCodeOfThisInOwnHashCode(functionName, arguments))
        {
            functionName = ::constants::call::DEFAULT_HASH_CODE_NATIVE;
        }

        // MYT-608: an unqualified static call inside a class compiles as its
        // qualified form `S::m(...)`, so it gets that path's overload
        // resolution, type-argument inference and argument checks.
        // A free function imported under an alias compiles under its own name.
        else
        {
            functionName = types::UnqualifiedCallTarget::nameOf(
                *node, ctx.currentClassNode, ctx.inInstanceMethod, ctx.inStaticMethod, *ctx.env);
        }

        // Such a call never names a method, whatever the class calls its own.
        const bool callsImport = functionName != node->getFunctionName() && functionName == node->getImportedName();

        // The class's own instance method, called on `this`.
        if (!callsImport &&
            types::UnqualifiedCallTarget::instanceMethod(ctx.currentClassNode, ctx.inInstanceMethod,
                                                         functionName, arguments.size()))
        {
            emitOwnInstanceMethodCall(node);
            return std::monostate{};
        }

        // Resolve overload FIRST for regular function calls — generic type binding
        // setup needs the mangled name to find the correct metadata.
        std::string resolvedFunctionName = functionName;
        if (functionName.find("::") != std::string::npos)
        {
            // MYT-602: `Cls::m(x)` binds and checks against the static
            // overload's metadata, like a free generic function call.
            resolvedFunctionName = resolveStaticCallMetadataName(node, functionName);
        }
        else
        {
            // MYT-721: inside a class too (the last registered overload ran there).
            resolvedFunctionName = overloadResolver->resolveFunctionOverload(
                functionName, arguments, node->getLocation(), node->getGenericTypeArguments());
        }

        // Pushed when there are none too: the bindings of a call this one is an
        // argument of are not this function's.
        const auto bindings = typeArgumentsOf(*node, resolvedFunctionName);
        ctx.pushGenericTypeBindings(bindings);
        if (!bindings.empty())
        {
            cacheReturnType(node, resolvedFunctionName);
        }
        validateFunctionParameters(node, functionName, resolvedFunctionName, arguments);

        auto outerBindings = std::exchange(pendingBindings_, bindings);
        if (functionName.find("::") != std::string::npos)
        {
            emitStaticMethodCall(node, functionName, arguments);
        }
        else
        {
            // Use pre-resolved name to avoid double resolution.
            emitRegularFunctionCall(node, resolvedFunctionName, arguments);
        }
        pendingBindings_ = std::move(outerBindings);
        ctx.popGenericTypeBindings();

        return std::monostate{};
    }

    void FunctionCallHelper::emitBindTypeArgsIfNeeded(ast::ASTNode* node)
    {
        // MYT-228: stages them onto ExecutionContext::pendingTypeArgs. The next
        // pushCallFrame (triggered by the terminal CALL_*) consumes them.
        emitBindTypeArgs(ctx, node, pendingBindings_);
    }
}
