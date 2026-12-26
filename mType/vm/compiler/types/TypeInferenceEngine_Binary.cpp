#include "TypeInferenceEngine.hpp"
#include "BoxOperatorPlan.hpp"
#include "TypeValidator.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../token/TokenType.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    // A `T extends Int` is an Int to an operator.
    std::string TypeInferenceEngine::inferOperandClassName(ast::ASTNode* operand) const
    {
        const std::string name = inferExpressionClassName(operand);
        return typeValidator ? typeValidator->operandKinds().readAs(name) : name;
    }

    bool TypeInferenceEngine::tryBinaryOperatorOverload(
        ast::BinaryOpNode* binOp,
        value::ValueType /*leftType*/,
        value::ValueType /*rightType*/,
        std::string& outLeftClassName) const
    {
        // MYT-612: exactly the compiler's decision (BoxOperatorPlan, used by
        // ExpressionCompiler::tryEmitOperatorOverloading). MYT-611 aligned
        // comparisons only; arithmetic still counted `intVar + boxedInt` and
        // operands of two box classes as overloads (an `Int` result) while the
        // compiler emitted a primitive operation.
        outLeftClassName.clear();
        const auto plan = BoxOperatorPlan::of(*this, binOp->getLeft(), binOp->getRight(), binOp->getOperator());
        if (!plan)
        {
            return false;
        }
        outLeftClassName = plan->boxClass;
        return true;
    }

    value::ValueType TypeInferenceEngine::inferArithmeticBinaryType(
        token::TokenType op,
        value::ValueType leftType,
        value::ValueType rightType) const
    {
        if (op == token::TokenType::PLUS || op == token::TokenType::MINUS ||
            op == token::TokenType::MULTIPLY || op == token::TokenType::DIVIDE ||
            op == token::TokenType::MODULO) {
            if (leftType == value::ValueType::FLOAT || rightType == value::ValueType::FLOAT) {
                return value::ValueType::FLOAT;
            }
            if (leftType == value::ValueType::INT && rightType == value::ValueType::INT) {
                return value::ValueType::INT;
            }
        }

        return value::ValueType::VOID;
    }

    value::ValueType TypeInferenceEngine::inferBitwiseBinaryType(
        token::TokenType op,
        value::ValueType leftType,
        value::ValueType rightType) const
    {
        if ((op == token::TokenType::BITWISE_AND || op == token::TokenType::BITWISE_OR ||
             op == token::TokenType::BITWISE_XOR || op == token::TokenType::LEFT_SHIFT ||
             op == token::TokenType::RIGHT_SHIFT) &&
            leftType == value::ValueType::INT && rightType == value::ValueType::INT) {
            return value::ValueType::INT;
        }
        return value::ValueType::VOID;
    }

    value::ValueType TypeInferenceEngine::inferBinaryOperationType(ast::BinaryOpNode* binOp) const
    {
        const auto op = binOp->getOperator();
        // Logical ops always return primitive bool (Bool objects auto-unboxed)
        if (op == token::TokenType::AND || op == token::TokenType::OR) {
            return value::ValueType::BOOL;
        }
        auto leftType = inferExpressionType(binOp->getLeft());
        auto rightType = inferExpressionType(binOp->getRight());

        std::string leftClassName;
        if (tryBinaryOperatorOverload(binOp, leftType, rightType, leftClassName))
        {
            return value::ValueType::OBJECT;  // a box's method returns a box
        }

        // MYT-612: a box operand the compiler unboxes counts as its primitive
        // (`intVar + boxedInt` is an int).
        const std::string leftClass =
            leftType == value::ValueType::OBJECT ? inferOperandClassName(binOp->getLeft()) : "";
        const std::string rightClass =
            rightType == value::ValueType::OBJECT ? inferOperandClassName(binOp->getRight()) : "";
        const auto unboxedLeft = BoxOperatorPlan::unboxedOperand(leftType, leftClass, rightType, rightClass, op);
        rightType = BoxOperatorPlan::unboxedOperand(rightType, rightClass, leftType, leftClass, op);
        leftType = unboxedLeft;

        if (op == token::TokenType::PLUS && typeValidator)
        {
            const OperandKinds kinds = typeValidator->operandKinds();
            if (OperatorTable::joinsTexts(kinds.of(leftType, leftClass), kinds.of(rightType, rightClass)))
            {
                return value::ValueType::STRING;
            }
        }

        if (OperatorTable::isEquality(op) || OperatorTable::isOrdering(op))
        {
            return value::ValueType::BOOL;
        }
        const auto arithmetic = inferArithmeticBinaryType(op, leftType, rightType);
        return arithmetic != value::ValueType::VOID ? arithmetic : inferBitwiseBinaryType(op, leftType, rightType);
    }
}
