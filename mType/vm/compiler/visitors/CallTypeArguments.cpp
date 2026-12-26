#include "CallTypeArguments.hpp"
#include <algorithm>
#include <cstddef>
#include "../types/TypeParameterRename.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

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
            inference.applyExpectedType({callee.genericTypeParameters, callee.returnType}, expected.expectedClassName, bindings,
                                        call.location);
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
}
