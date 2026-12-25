#include "ElementRead.hpp"
#include <cstdint>
#include "CompilerContext.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/NullableSpelling.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    void ElementRead::setTakesNull(ast::ASTNode* value, bool takesNull)
    {
        if (auto* element = dynamic_cast<ast::IndexAccessNode*>(value))
        {
            element->setReaderTakesNull(takesNull);
        }
        else if (auto* conditional = dynamic_cast<ast::TernaryOpNode*>(value))
        {
            setTakesNull(conditional->getTrueExpression(), takesNull);
            setTakesNull(conditional->getFalseExpression(), takesNull);
        }
    }

    void ElementRead::compileArray(CompilerContext& ctx, ast::ASTNode* array)
    {
        if (ctx.typeInference.inferExpressionNullable(array))
        {
            throw errors::TypeException("Cannot index an array that may be null. Add a null check "
                                        "(if (x != null) { ... }) or change its declared type to non-nullable.",
                                        array->getLocation());
        }
        array->accept(ctx.visitor);
    }

    void ElementRead::emit(CompilerContext& ctx, const ast::IndexAccessNode* element, ast::ASTNode* site)
    {
        emit(ctx, elementType(ctx, element->getCollection()), element->readerTakesNull(), site);
    }

    void ElementRead::emit(CompilerContext& ctx, const std::string& elementType, bool takesNull, ast::ASTNode* site)
    {
        const bool mayBeNull = takesNull || elementType.empty() || TypeConversionUtils::isNullableType(elementType) ||
            types::NullableSpelling::isPrimitive(elementType) || isTypeParamInScope(ctx, elementType);
        if (mayBeNull)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_GET, site);
            return;
        }
        const uint64_t typeIndex = ctx.program.getConstantPool().addString(elementType);
        ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_GET, typeIndex, site);
    }

    std::string ElementRead::elementType(CompilerContext& ctx, ast::ASTNode* array)
    {
        return ctx.typeInference.inferExpressionType(array) == value::ValueType::ARRAY
            ? elementType(ctx.typeInference.inferExpressionClassName(array)) : "";
    }

    std::string ElementRead::elementType(const std::string& arrayType)
    {
        // MYT-599, MYT-600: one trailing `[]` only, so "Box<Int[]>[]" gives
        // "Box<Int[]>" and "Num[][]" gives "Num[]".
        const std::string array = TypeConversionUtils::stripNullable(arrayType);
        return TypeConversionUtils::hasArraySuffix(array) ? TypeConversionUtils::peelArrayDimension(array) : "";
    }
}
