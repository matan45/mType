#include "ImplicitReceiverCall.hpp"
#include <unordered_map>
#include "ObjectEqualsArgument.hpp"
#include "ParameterValidator.hpp"
#include "TypedArgumentCompiler.hpp"
#include "../types/ObjectEqualsFallback.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    std::string ImplicitReceiverCall::compileArguments(CompilerContext& ctx,
                                                       overload::OverloadResolutionHelper& overloads,
                                                       const std::string& declaredReceiver, const std::string& name,
                                                       const Arguments& arguments,
                                                       const ast::SourceLocation& location)
    {
        const std::string receiverType = types::ObjectEqualsFallback::receiverTypeOf(
            *ctx.env, ctx.typeInference, declaredReceiver, name, arguments);
        ObjectEqualsArgument::require(ctx, receiverType.empty() ? "Object" : receiverType, name, arguments, location);
        const auto receiver = ctx.env->findClass(::types::TypeConversionUtils::extractBaseTypeName(receiverType));
        const std::string resolved = receiver
            ? overloads.resolveInstanceMethodOverload(receiverType, name, arguments, location) : name;
        if (!runtimeTypes::klass::SignatureUtils::hasSignature(resolved))
        {
            TypedArgumentCompiler::compile(ctx, arguments,
                                           TypedArgumentCompiler::methodParameters(receiver, name, arguments.size()));
            return name;
        }

        const auto declared = receiver->findInstanceMethodForCallNameCached(resolved, arguments.size());
        if (!declared.method)
        {
            // No overload takes this many arguments: the count check says so.
            ParameterValidator(ctx).validateMethodParameters(name, resolved, arguments, location);
            TypedArgumentCompiler::compile(ctx, arguments, {});
            return name;
        }

        // An inherited method's class type parameters, as the receiver binds
        // them. Pushed when there are none too: the bindings of a call this
        // one is an argument of are not this method's.
        const auto bindings = types::SupertypeProjector(*ctx.env).ownerBindings(receiverType,
                                                                               declared.definingClassName);
        ctx.pushGenericTypeBindings(bindings.value_or(std::unordered_map<std::string, std::string>{}));
        ParameterValidator(ctx).validateMethodParameters(name, declared.qualifiedName, arguments, location);
        std::vector<std::string> parameterTypes;
        for (const auto& [parameterName, type] : declared.method->getUnifiedParameters())
        {
            parameterTypes.push_back(type ? ctx.resolveGenericType(type->toString()) : "");
        }
        ctx.popGenericTypeBindings();
        TypedArgumentCompiler::compile(ctx, arguments, parameterTypes);
        return resolved;
    }
}
