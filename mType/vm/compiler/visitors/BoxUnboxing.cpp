#include "BoxUnboxing.hpp"
#include <cstddef>
#include <cstdint>
#include "OpenValueCheck.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    bool BoxUnboxing::isLoaded(const CompilerContext& ctx, const std::string& boxName)
    {
        return ctx.env->findClass(boxName) != nullptr;
    }

    void BoxUnboxing::unboxTo(CompilerContext& ctx, value::ValueType targetType, ast::ASTNode* value,
                              value::ValueType valueType, const std::string& valueClassName)
    {
        if (!value)
        {
            return;
        }
        if (valueType == value::ValueType::VOID || valueType == value::ValueType::FLOAT ||
            (valueType == value::ValueType::OBJECT && valueClassName.empty()))
        {
            OpenValueCheck::convertTo(ctx, targetType, value);
        }
        else if (valueType == value::ValueType::OBJECT &&
                 ::types::TypeConversionUtils::isBoxClassFor(targetType, valueClassName) && isLoaded(ctx, valueClassName))
        {
            emitGetValue(ctx, value);
        }
    }

    void BoxUnboxing::unboxTo(CompilerContext& ctx, value::ValueType targetType, ast::ASTNode* value)
    {
        if (!value)
        {
            return;
        }
        const value::ValueType valueType = ctx.typeInference.inferExpressionType(value);
        unboxTo(ctx, targetType, value, valueType,
                valueType == value::ValueType::OBJECT ? ctx.typeInference.inferExpressionClassName(value) : "");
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

    bool BoxUnboxing::boxTo(CompilerContext& ctx, const std::string& targetTypeName, ast::ASTNode* value)
    {
        const std::string boxName = ::types::TypeConversionUtils::stripNullable(targetTypeName);
        if (!value || !::types::TypeConversionUtils::isBoxClassFor(
                          ctx.typeInference.inferExpressionType(value), boxName) || !isLoaded(ctx, boxName))
        {
            return false;
        }
        emitBox(ctx, boxName, value);
        return true;
    }

    void BoxUnboxing::emitBox(CompilerContext& ctx, const std::string& boxName, ast::ASTNode* value)
    {
        const uint64_t classNameIndex = ctx.program.getConstantPool().addString(boxName);
        const auto boxClass = ctx.env->findClass(boxName);
        if (boxClass && boxClass->isValueClass())
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_VALUE_OBJECT, classNameIndex, 1u, value);
            ctx.emitter.emitWithLocation(bytecode::OpCode::OBJECT_TO_VALUE, value);
        }
        else
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_OBJECT, classNameIndex, 1u, value);
        }
    }

    void BoxUnboxing::emitGetValue(CompilerContext& ctx, ast::ASTNode* value)
    {
        const size_t methodNameIndex = ctx.program.getConstantPool().addString("getValue");
        ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD,
                                     static_cast<uint64_t>(methodNameIndex), 0u, value);
    }

    void BoxUnboxing::emitGetValueOrNull(CompilerContext& ctx, ast::ASTNode* value)
    {
        ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, value);
        const size_t isNull = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_NULL, value);
        emitGetValue(ctx, value);
        ctx.emitter.patchJump(isNull);
    }
}
