#include "CallTypeArguments.hpp"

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

        const auto open = types::TypeArgumentInference::openIn(callee, bindings);
        if (!open.empty())
        {
            throw types::TypeArgumentInference::notInferred(open, call.kind, call.name, call.location);
        }
        return bindings;
    }
}
