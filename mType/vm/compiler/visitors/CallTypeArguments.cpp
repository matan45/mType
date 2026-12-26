#include "CallTypeArguments.hpp"
#include <algorithm>
#include <cstddef>
#include "GenericScopeHelper.hpp"
#include "../registration/TypeParameterFacts.hpp"
#include "../types/GenericBoundChecker.hpp"
#include "../types/TypeParameterRename.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        bool isLeftToLambda(const CallTypeArguments::Call& call, const CallTypeArguments::FunctionMetadata& callee,
                            const std::string& typeParameter)
        {
            for (size_t i = 0; i < call.arguments.size() && i < callee.parameterTypes.size(); ++i)
            {
                const auto names = ::types::TypeConversionUtils::typeIdentifiers(callee.parameterTypes[i]);
                if (dynamic_cast<ast::nodes::expressions::LambdaNode*>(call.arguments[i].get()) &&
                    std::find(names.begin(), names.end(), typeParameter) != names.end())
                {
                    return true;
                }
            }
            return false;
        }

        // What the call gives where it stands: under an `await`, what its promise holds.
        std::string resultOf(const CompilerContext& ctx, const std::string& returnType, bool isAwaited)
        {
            if (!isAwaited || !::types::BuiltinPromise::isNamedBy(returnType, ctx.env.get()))
            {
                return returnType;
            }
            const auto held = ::types::TypeSubstitutionService().extractTypeArguments(
                ::types::TypeConversionUtils::stripNullable(returnType));
            return held.size() == 1 ? held.front() : returnType;
        }
    }

    CallTypeArguments::Bindings CallTypeArguments::infer(const CompilerContext& ctx, const Call& call,
                                                         const FunctionMetadata& callee)
    {
        const types::TypeArgumentInference inference(*ctx.env, ctx.typeValidator);
        auto bindings = inference.fromArguments(callee, ctx.typeInference.argumentTypeNames(call.arguments, callee),
                                                call.location);
        const auto expected = ctx.getCurrentExpectedTypeContext();
        const bool isReference = expected.expectedType == value::ValueType::OBJECT ||
            expected.expectedType == value::ValueType::ARRAY;
        if (expected.isActive && isReference && !expected.expectedClassName.empty() && !callee.returnType.empty())
        {
            inference.applyExpectedType({callee.genericTypeParameters,
                                         resultOf(ctx, callee.returnType, expected.isAwaited)},
                                        expected.expectedClassName, bindings, call.location);
        }

        std::string unbound;
        for (const auto& typeParameter : callee.genericTypeParameters)
        {
            if (!bindings.contains(typeParameter) &&
                !(call.takesOpenLambdas && isLeftToLambda(call, callee, typeParameter)))
            {
                unbound += (unbound.empty() ? "'" : ", '") + types::TypeParameterRename::undo(typeParameter) + "'";
            }
        }
        if (!unbound.empty())
        {
            throw errors::TypeException("Cannot infer type parameter(s) " + unbound + " for " + call.kind + " '" +
                                            call.name + "'. Provide explicit type arguments like '" + call.name +
                                            "<Type>(...)'",
                                        call.location);
        }
        return bindings;
    }

    void CallTypeArguments::requireBounds(const CompilerContext& ctx, const Call& call,
                                          const FunctionMetadata& callee, const Bindings& bindings)
    {
        const auto& bounds = callee.genericTypeParameterBounds;
        if (std::all_of(bounds.begin(), bounds.end(), [](const auto& ofOne) { return ofOne.empty(); }))
        {
            return;
        }
        const auto violation = types::GenericBoundChecker(*ctx.env).checkCall(
            call.kind + " '" + call.name + "'",
            registration::recordedTypeParameters(callee.genericTypeParameters, bounds), bindings,
            typeParametersInScope(ctx));
        if (violation)
        {
            throw errors::TypeException(types::TypeParameterRename::undo(violation->message), call.location);
        }
    }
}
