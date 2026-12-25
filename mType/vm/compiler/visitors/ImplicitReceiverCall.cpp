#include "ImplicitReceiverCall.hpp"
#include <unordered_map>
#include "GenericScopeHelper.hpp"
#include "ObjectEqualsArgument.hpp"
#include "ParameterValidator.hpp"
#include "TypedArgumentCompiler.hpp"
#include "../types/ObjectEqualsFallback.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../types/TypeParameterSpelling.hpp"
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
            std::vector<types::ExpectedParameter> parameters;
            for (auto& type : TypedArgumentCompiler::methodParameters(receiver, name, arguments.size()))
            {
                const bool isOpen = types::TypeParameterSpelling::isIn(*ctx.env, type);
                parameters.push_back({std::move(type), isOpen});
            }
            TypedArgumentCompiler::compile(ctx, arguments, parameters);
            return resolved;
        }

        const auto declared = receiver->findDeclaredMethodForCallName(resolved, arguments.size(), *ctx.env);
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
        const auto bindings = types::SupertypeProjector(*ctx.env)
                                  .ownerBindings(ctx.typeInference.withOwnTypeArguments(receiverType),
                                                 declared.definingClassName)
                                  .value_or(std::unordered_map<std::string, std::string>{});
        ctx.pushGenericTypeBindings(bindings);
        ParameterValidator(ctx).validateMethodParameters(name, declared.qualifiedName, arguments, location);
        ctx.popGenericTypeBindings();

        const auto typeParameters = calleeTypeParameters(
            ctx, types::TypeInferenceEngine::namesOf(declared.method->getGenericTypeParameters()), false,
            declared.definingClassName);
        std::vector<types::ExpectedParameter> parameters;
        for (const auto& [parameterName, type] : declared.method->getUnifiedParameters())
        {
            parameters.push_back(expectedParameter(type ? type->toString() : "", typeParameters, bindings));
        }
        TypedArgumentCompiler::compile(ctx, arguments, parameters);
        return resolved;
    }
}
