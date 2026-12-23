#include "BoxUnboxing.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    void BoxUnboxing::unboxTo(CompilerContext& ctx, value::ValueType targetType, ast::ASTNode* value,
                              value::ValueType valueType, const std::string& valueClassName)
    {
        if (!value || valueType != value::ValueType::OBJECT ||
            !::types::TypeConversionUtils::isBoxClassFor(targetType, valueClassName))
        {
            return;
        }
        emitGetValue(ctx, value);
    }

    void BoxUnboxing::unboxTo(CompilerContext& ctx, value::ValueType targetType, ast::ASTNode* value)
    {
        if (!value)
        {
            return;
        }
        const value::ValueType valueType = ctx.typeInference.inferExpressionType(value);
        if (valueType != value::ValueType::OBJECT)
        {
            return;
        }
        unboxTo(ctx, targetType, value, valueType, ctx.typeInference.inferExpressionClassName(value));
    }

    void BoxUnboxing::unboxTo(CompilerContext& ctx, const std::string& targetTypeName, ast::ASTNode* value)
    {
        if (targetTypeName.empty())
        {
            return;
        }
        unboxTo(ctx, ::types::TypeConversionUtils::stringToValueType(
                         ::types::TypeConversionUtils::stripNullable(targetTypeName)), value);
    }

    void BoxUnboxing::emitGetValue(CompilerContext& ctx, ast::ASTNode* value)
    {
        const size_t methodNameIndex = ctx.program.getConstantPool().addString("getValue");
        ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD,
                                     static_cast<uint64_t>(methodNameIndex), 0u, value);
    }
}
