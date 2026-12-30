#include "OpenValueCheck.hpp"
#include <cstdint>
#include "../types/NullableSpelling.hpp"
#include "../types/OperandKind.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    namespace
    {
        bool isPrimitive(value::ValueType type)
        {
            return !TypeConversionUtils::boxClassOf(type).empty();
        }

        bool isNumber(value::ValueType type)
        {
            return type == value::ValueType::INT || type == value::ValueType::FLOAT;
        }

        // The primitive that the box class `className` holds; VOID for any other class.
        value::ValueType primitiveOfBox(const std::string& className)
        {
            for (const auto type : {value::ValueType::INT, value::ValueType::FLOAT, value::ValueType::BOOL,
                                    value::ValueType::STRING})
            {
                if (TypeConversionUtils::isBoxClassFor(type, className))
                {
                    return type;
                }
            }
            return value::ValueType::VOID;
        }

        // Whether a value of `openType` (of openTypeOf) can be a box.
        bool canBeBox(const std::string& openType)
        {
            return !openType.empty() && openType != "void" && !types::NullableSpelling::isPrimitive(openType);
        }
    }

    bool OpenValueCheck::isOpen(const CompilerContext& ctx, ast::ASTNode* value)
    {
        return canBeBox(ctx.typeInference.openTypeOf(value));
    }

    void OpenValueCheck::convertTo(CompilerContext& ctx, value::ValueType target, ast::ASTNode* value, bool takesNull)
    {
        if (isPrimitive(target))
        {
            convert(ctx, target, ctx.typeInference.openTypeOf(value), value, takesNull);
        }
    }

    bool OpenValueCheck::convert(CompilerContext& ctx, value::ValueType target, const std::string& openType,
                                 ast::ASTNode* place, bool takesNull)
    {
        if (!isPrimitive(target) || !canBeBox(openType))
        {
            return false;
        }
        emit(ctx, target, takesNull, place);
        return true;
    }

    value::ValueType OpenValueCheck::besideOperand(const CompilerContext& ctx, ast::ASTNode* operand,
                                                   value::ValueType type, value::ValueType other,
                                                   const std::string& otherClassName, token::TokenType op)
    {
        if (type != value::ValueType::VOID || op == token::TokenType::PLUS)
        {
            return type;
        }
        const value::ValueType primitive = other == value::ValueType::OBJECT ? primitiveOfBox(otherClassName) : other;
        const bool isOperand = types::OperatorTable::isEquality(op) ? isPrimitive(primitive) : isNumber(primitive);
        return isOperand && isOpen(ctx, operand) ? primitive : type;
    }

    void OpenValueCheck::emit(CompilerContext& ctx, value::ValueType target, bool takesNull, ast::ASTNode* place)
    {
        const std::string typeName = TypeConversionUtils::getTypeDisplayName(target) + (takesNull ? "?" : "");
        ctx.emitter.emitWithLocation(bytecode::OpCode::CHECK_TYPE,
                                     static_cast<uint64_t>(ctx.program.getConstantPool().addString(typeName)), place);
    }
}
