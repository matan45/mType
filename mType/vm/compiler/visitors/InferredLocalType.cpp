#include "InferredLocalType.hpp"
#include "CompilerContext.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::visitors
{
    InferredLocalType InferredLocalType::of(CompilerContext& ctx, ast::AssignmentNode* node)
    {
        auto* value = node->getValue();
        const std::string& name = node->getVariableName();
        if (!value || ctx.typeInference.isEffectivelyNullLiteral(value))
        {
            throw errors::TypeException(
                "Cannot infer type for local variable '" + name + "': its initializer is null. "
                "Declare it with a type.",
                node->getLocation());
        }
        if (ctx.typeInference.isVoidCall(value))
        {
            throw errors::TypeException(
                "Cannot infer type for local variable '" + name + "': its initializer returns void.",
                node->getLocation());
        }

        InferredLocalType inferred;
        inferred.type = ctx.typeInference.inferExpressionType(value);
        switch (inferred.type)
        {
        case value::ValueType::INT:
        case value::ValueType::FLOAT:
        case value::ValueType::BOOL:
        case value::ValueType::STRING:
            // Primitive variables carry no class name (as `int x = 2;` declares).
            break;
        case value::ValueType::OBJECT:
        case value::ValueType::ARRAY:
            inferred.className = ctx.typeInference.inferExpressionClassName(value);
            if (inferred.className.empty())
            {
                // An object of unknown class: as untyped as before.
                inferred.type = value::ValueType::VOID;
            }
            break;
        default:
            inferred.type = value::ValueType::VOID;
            break;
        }
        inferred.nullable = inferred.type != value::ValueType::VOID && ctx.typeInference.inferExpressionNullable(value);
        return inferred;
    }
}
