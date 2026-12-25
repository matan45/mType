#include "ImplicitReceiverCall.hpp"
#include "GenericScopeHelper.hpp"
#include "InstanceCallee.hpp"
#include "ObjectEqualsArgument.hpp"
#include "ParameterValidator.hpp"
#include "TypedArgumentCompiler.hpp"
#include "../types/ObjectEqualsFallback.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"

namespace vm::compiler::visitors
{
    std::string ImplicitReceiverCall::compileArguments(CompilerContext& ctx,
                                                       overload::OverloadResolutionHelper& overloads,
                                                       const std::string& declaredReceiver, ast::MethodCallNode& call)
    {
        const std::string& name = call.getMethodName();
        const auto& arguments = call.getArguments();
        const auto& location = call.getLocation();
        const std::string receiverType = types::ObjectEqualsFallback::receiverTypeOf(
            *ctx.env, ctx.typeInference, declaredReceiver, name, arguments);
        ObjectEqualsArgument::require(ctx, receiverType.empty() ? "Object" : receiverType, name, arguments, location);
        const std::string resolved = overloads.resolveInstanceMethodOverload(receiverType, name, arguments, location,
                                                                             call.getGenericTypeArguments());
        const InstanceCallee callee(ctx, call, receiverType, resolved);
        if (!callee.inferredResult().empty())
        {
            ctx.resolvedTypes[&call] = callee.inferredResult();
        }

        // Pushed when there are none too: the bindings of a call this one is
        // an argument of are not this method's.
        ctx.pushGenericTypeBindings(callee.bindings());
        if (callee.isClassMethod())
        {
            ParameterValidator(ctx).validateMethodParameters(name, callee.declaringName(), arguments, location);
        }
        ctx.popGenericTypeBindings();
        TypedArgumentCompiler::compile(ctx, arguments, callee.parameters(), !callee.isNative());
        emitBindTypeArgs(ctx, &call, callee.positionalTypeArguments());
        return runtimeTypes::klass::SignatureUtils::hasSignature(resolved) ? resolved : name;
    }
}
