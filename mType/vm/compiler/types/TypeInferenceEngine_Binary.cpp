#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include "BoxOperatorPlan.hpp"
#include "SupertypeProjector.hpp"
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
    // Only a string counted, so `text + 1.5` with a String, and `point + 1.5`,
    // were typed as float.
    bool TypeInferenceEngine::makesConcatenation(value::ValueType type, const std::string& className,
                                                 value::ValueType otherType) const
    {
        return type == value::ValueType::STRING ||
               (type == value::ValueType::OBJECT && isNeverNumber(className)) ||
               (type == value::ValueType::BOOL && otherType == value::ValueType::OBJECT);
    }

    bool TypeInferenceEngine::isNeverNumber(const std::string& typeName) const
    {
        using ::types::TypeConversionUtils;
        const std::string name = TypeConversionUtils::extractBaseTypeName(TypeConversionUtils::stripNullable(typeName));
        if (const auto bounds = typeParameterBounds ? typeParameterBounds(name) : std::nullopt)
        {
            return std::any_of(bounds->begin(), bounds->end(),
                               [this](const std::string& bound) { return isNeverNumber(bound); });
        }
        if (name == "String" || name == "Bool")
        {
            return true;
        }
        if (name == "Object" || !environment || !(environment->findClass(name) || environment->findInterface(name)))
        {
            return false;
        }
        const SupertypeProjector supertypes(*environment);
        return !supertypes.farthest("Int", name) && !supertypes.farthest("Float", name);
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
            op == token::TokenType::MULTIPLY || op == token::TokenType::DIVIDE) {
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
        if ((op == token::TokenType::MODULO ||
             op == token::TokenType::BITWISE_AND || op == token::TokenType::BITWISE_OR ||
             op == token::TokenType::BITWISE_XOR || op == token::TokenType::LEFT_SHIFT ||
             op == token::TokenType::RIGHT_SHIFT) &&
            leftType == value::ValueType::INT && rightType == value::ValueType::INT) {
            return value::ValueType::INT;
        }
        return value::ValueType::VOID;
    }

    value::ValueType TypeInferenceEngine::inferBinaryOperationType(ast::BinaryOpNode* binOp) const
    {
        auto leftType = inferExpressionType(binOp->getLeft());
        auto rightType = inferExpressionType(binOp->getRight());
        auto op = binOp->getOperator();

        // Logical ops always return primitive bool (Bool objects auto-unboxed)
        if (op == token::TokenType::AND || op == token::TokenType::OR) {
            return value::ValueType::BOOL;
        }

        std::string leftClassName;
        if (tryBinaryOperatorOverload(binOp, leftType, rightType, leftClassName))
        {
            return value::ValueType::OBJECT;  // a box's method returns a box
        }

        // MYT-612: a box operand the compiler unboxes counts as its primitive
        // (`intVar + boxedInt` is an int).
        const std::string leftClass =
            leftType == value::ValueType::OBJECT ? inferExpressionClassName(binOp->getLeft()) : "";
        const std::string rightClass =
            rightType == value::ValueType::OBJECT ? inferExpressionClassName(binOp->getRight()) : "";
        const auto unboxedLeft = BoxOperatorPlan::unboxedOperand(leftType, leftClass, rightType, rightClass, op);
        rightType = BoxOperatorPlan::unboxedOperand(rightType, rightClass, leftType, leftClass, op);
        leftType = unboxedLeft;

        if (op == token::TokenType::PLUS && (makesConcatenation(leftType, leftClass, rightType) ||
                                             makesConcatenation(rightType, rightClass, leftType)))
        {
            return value::ValueType::STRING;
        }

        auto arith = inferArithmeticBinaryType(op, leftType, rightType);
        if (arith != value::ValueType::VOID) {
            return arith;
        }

        auto bitwise = inferBitwiseBinaryType(op, leftType, rightType);
        if (bitwise != value::ValueType::VOID) {
            return bitwise;
        }

        if (op == token::TokenType::EQUALS || op == token::TokenType::NOT_EQUALS ||
            op == token::TokenType::LESS || op == token::TokenType::GREATER ||
            op == token::TokenType::LESS_EQUALS || op == token::TokenType::GREATER_EQUALS) {
            return value::ValueType::BOOL;
        }

        return value::ValueType::VOID;
    }
}
