#include "OperationTypes.hpp"

#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/NewNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../mType/ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/BoolNode.hpp"
#include "../../../mType/ast/nodes/expressions/FloatNode.hpp"
#include "../../../mType/ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../mType/ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../../../mType/ast/nodes/expressions/IntegerNode.hpp"
#include "../../../mType/ast/nodes/expressions/StringNode.hpp"
#include "../../../mType/ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/token/TokenType.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        namespace nodes = ast::nodes::expressions;
        using value::ParameterType;
        using value::ValueType;
        using Op = token::TokenType;
        using Type = std::optional<ParameterType>;

        template <typename... Nodes>
        bool isOneOf(const ast::ASTNode* node)
        {
            return (dynamic_cast<const Nodes*>(node) || ...);
        }

        bool isOrdering(Op op)
        {
            return op == Op::LESS || op == Op::GREATER || op == Op::LESS_EQUALS || op == Op::GREATER_EQUALS;
        }

        bool isArithmetic(Op op)
        {
            return op == Op::PLUS || op == Op::MINUS || op == Op::MULTIPLY || op == Op::DIVIDE;
        }

        bool isInteger(Op op)
        {
            return op == Op::MODULO || op == Op::BITWISE_AND || op == Op::BITWISE_OR || op == Op::BITWISE_XOR ||
                   op == Op::LEFT_SHIFT || op == Op::RIGHT_SHIFT;
        }

        // What an Int, Float, Bool or String holds; VOID for any other type.
        ValueType heldBy(const Type& type)
        {
            if (!type || !type->className) return ValueType::VOID;
            for (const auto held : {ValueType::INT, ValueType::FLOAT, ValueType::BOOL, ValueType::STRING}) {
                if (::types::TypeConversionUtils::isBoxClassFor(held, *type->className)) return held;
            }
            return ValueType::VOID;
        }

        // The box whose method `left op right` calls, if it does: both operands
        // are the same box, or one is and the other a literal of what it holds.
        // The result of a call on the right side is unboxed instead.
        Type calledBox(const nodes::BinaryExpNode& operation, const Type& left, const Type& right)
        {
            const Op op = operation.getOperator();
            if (!left || !right || !(isArithmetic(op) || op == Op::MODULO || isOrdering(op))) {
                return std::nullopt;
            }
            const ValueType leftHeld = heldBy(left);
            const ValueType rightHeld = heldBy(right);
            const bool leftLiteral = isOneOf<nodes::IntegerNode, nodes::FloatNode, nodes::BoolNode>(operation.getLeft());
            const bool rightLiteral =
                isOneOf<nodes::IntegerNode, nodes::FloatNode, nodes::BoolNode, nodes::StringNode>(operation.getRight());
            if (leftHeld != ValueType::VOID && rightLiteral && right->basicType == leftHeld) return left;
            const bool simple = isOneOf<nodes::VariableNode, nodes::IndexAccessNode, nodes::BinaryExpNode,
                                        ast::nodes::classes::NewNode, ast::nodes::classes::MemberAccessNode,
                                        ast::nodes::classes::SuperMemberAccessNode>(operation.getRight());
            if (rightHeld == ValueType::VOID || !simple) return std::nullopt;
            return leftHeld == rightHeld || (leftLiteral && left->basicType == rightHeld) ? right : std::nullopt;
        }

        // Whether `operand + other`, no box call, puts two texts together
        // because of this operand.
        bool makesText(const Type& operand, const Type& other)
        {
            if (!operand) return false;
            if (operand->basicType == ValueType::STRING) return true;
            const ValueType held = heldBy(operand);
            if (held == ValueType::STRING || held == ValueType::BOOL) return other.has_value();
            return operand->basicType == ValueType::BOOL && other && other->basicType == ValueType::OBJECT;
        }

        ValueType numberIn(const Type& type)
        {
            const ValueType held = heldBy(type);
            if (held == ValueType::INT || held == ValueType::FLOAT) return held;
            return type ? type->basicType : ValueType::VOID;
        }

        Type binaryType(const nodes::BinaryExpNode& operation, const OperandType& typeOf)
        {
            const Op op = operation.getOperator();
            if (op == Op::AND || op == Op::OR || op == Op::EQUALS || op == Op::NOT_EQUALS) {
                return ParameterType(ValueType::BOOL);
            }
            const Type left = typeOf(operation.getLeft());
            const Type right = typeOf(operation.getRight());
            const Type box = calledBox(operation, left, right);
            if (isOrdering(op)) return box ? ParameterType::forClass("Bool") : ParameterType(ValueType::BOOL);
            if (box) return box;

            const ValueType first = numberIn(left);
            const ValueType second = numberIn(right);
            if (op == Op::PLUS && (makesText(left, right) || makesText(right, left))) {
                return ParameterType(ValueType::STRING);
            }
            if (isArithmetic(op) && (first == ValueType::FLOAT || second == ValueType::FLOAT)) {
                return ParameterType(ValueType::FLOAT);
            }
            const bool integers = first == ValueType::INT && second == ValueType::INT;
            return integers && (isArithmetic(op) || isInteger(op)) ? Type(ParameterType(ValueType::INT)) : std::nullopt;
        }

        Type unaryType(const nodes::UnaryExpNode& operation, const OperandType& typeOf)
        {
            const Op op = operation.getOperator();
            if (op == Op::NOT) return ParameterType(ValueType::BOOL);
            const Type operand = typeOf(operation.getOperand());
            const bool counts = op == Op::INCREMENT || op == Op::DECREMENT;  // the variable's own type
            return counts || !operand ? operand : ParameterType(numberIn(operand));
        }

        Type ternaryType(const nodes::TernaryExpNode& operation, const OperandType& typeOf)
        {
            const Type first = typeOf(operation.getTrueExpression());
            const Type second = typeOf(operation.getFalseExpression());
            if (!first || !second) return std::nullopt;
            if (first->basicType == ValueType::NULL_TYPE) return second;
            if (second->basicType == ValueType::NULL_TYPE || first->toString() == second->toString()) return first;
            // Objects of two classes, or arrays of two types.
            if (first->basicType == second->basicType) return ParameterType(first->basicType);
            const auto isNumber = [](ValueType type) { return type == ValueType::INT || type == ValueType::FLOAT; };
            const bool numbers = isNumber(first->basicType) && isNumber(second->basicType);
            return numbers ? Type(ParameterType(ValueType::FLOAT)) : std::nullopt;
        }
    }

    std::optional<ParameterType> operationType(const ast::ASTNode& expression, const OperandType& typeOf)
    {
        if (const auto* binary = dynamic_cast<const nodes::BinaryExpNode*>(&expression)) {
            return binaryType(*binary, typeOf);
        }
        if (const auto* unary = dynamic_cast<const nodes::UnaryExpNode*>(&expression)) {
            return unaryType(*unary, typeOf);
        }
        if (dynamic_cast<const nodes::InstanceOfExpression*>(&expression)) return ParameterType(ValueType::BOOL);
        const auto* ternary = dynamic_cast<const nodes::TernaryExpNode*>(&expression);
        return ternary ? ternaryType(*ternary, typeOf) : std::nullopt;
    }
}
