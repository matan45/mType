#include "ExpressionCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "NumericWidening.hpp"

namespace vm::compiler::visitors
{
    // Compiles one operand of a non-overloaded binary operator. A box operand
    // may be unboxed (types::BoxOperatorPlan::unboxedOperand). MYT-606: in a comparison or
    // + - * /, an int operand facing a float is widened; MYT-609: so is one
    // unboxed from Int.
    void ExpressionCompiler::compileBinaryOperand(ast::ASTNode* operand, value::ValueType type,
                                                  value::ValueType compiled, value::ValueType otherCompiled,
                                                  token::TokenType op)
    {
        operand->accept(ctx.visitor);

        if (compiled != type)
        {
            size_t getValueIndex = ctx.program.getConstantPool().addString("getValue");
            ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD,
                                         static_cast<uint64_t>(getValueIndex),
                                         0u, operand);
        }

        if (NumericWidening::widensMixedOperands(op) && compiled == value::ValueType::INT &&
            otherCompiled == value::ValueType::FLOAT)
        {
            NumericWidening::emitIntToFloat(ctx, operand);
        }
    }
}
