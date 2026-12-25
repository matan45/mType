#include "CallTypeArguments.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::visitors
{
    types::TypeArgumentInference::Bindings CallTypeArguments::infer(
        const CompilerContext& ctx, const Call& call, const bytecode::BytecodeProgram::FunctionMetadata& callee)
    {
        std::vector<std::string> argumentTypes;
        for (const auto& argument : call.arguments)
        {
            argumentTypes.push_back(ctx.typeInference.argumentTypeName(argument.get()));
        }
        const types::TypeArgumentInference inference(*ctx.env, ctx.typeValidator);
        auto bindings = inference.fromArguments(callee, argumentTypes, call.location);
        const auto expected = ctx.getCurrentExpectedTypeContext();
        const bool isReference = expected.expectedType == value::ValueType::OBJECT ||
            expected.expectedType == value::ValueType::ARRAY;
        if (expected.isActive && isReference && !expected.expectedClassName.empty() && !callee.returnType.empty())
        {
            inference.applyExpectedType(callee, expected.expectedClassName, bindings, call.location);
        }

        std::string unbound;
        for (const auto& typeParameter : callee.genericTypeParameters)
        {
            if (!bindings.contains(typeParameter))
            {
                unbound += (unbound.empty() ? "'" : ", '") + typeParameter + "'";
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
