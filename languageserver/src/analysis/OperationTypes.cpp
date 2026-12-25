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
#include "../../../mType/vm/compiler/types/OperandKind.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        namespace nodes = ast::nodes::expressions;
        using value::ParameterType;
        using value::ValueType;
        using vm::compiler::types::OperandKind;
        using vm::compiler::types::OperandKinds;
        using vm::compiler::types::OperatorTable;
        using Op = token::TokenType;
        using Type = std::optional<ParameterType>;

        template <typename... Nodes>
        bool isOneOf(const ast::ASTNode* node)
        {
            return (dynamic_cast<const Nodes*>(node) || ...);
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
            if (!left || !right || !(OperatorTable::isArithmetic(op) || OperatorTable::isOrdering(op))) {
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

        OperandKind kindOf(const Type& type, const OperandKinds& kinds)
        {
            return type ? kinds.of(type->basicType, type->basicType == ValueType::OBJECT ? type->toString() : "")
                        : OperandKind::Unknown;
        }

        ValueType numberIn(const Type& type)
        {
            const ValueType held = heldBy(type);
            if (held == ValueType::INT || held == ValueType::FLOAT) return held;
            return type ? type->basicType : ValueType::VOID;
        }

        // What an operator makes is never null, also where an operand may be.
        Type nonNull(Type type)
        {
            if (type) type->nullable = false;
            return type;
        }

        Type binaryType(const nodes::BinaryExpNode& operation, const OperandType& typeOf, const OperandKinds& kinds)
        {
            const Op op = operation.getOperator();
            if (op == Op::AND || op == Op::OR || OperatorTable::isEquality(op)) {
                return ParameterType(ValueType::BOOL);
            }
            const Type left = typeOf(operation.getLeft());
            const Type right = typeOf(operation.getRight());
            const Type box = nonNull(calledBox(operation, left, right));
            if (OperatorTable::isOrdering(op)) return box ? ParameterType::forClass("Bool") : ParameterType(ValueType::BOOL);
            if (box) return box;

            const OperandKind first = kindOf(left, kinds);
            const OperandKind second = kindOf(right, kinds);
            if (op == Op::PLUS && OperatorTable::joinsTexts(first, second)) return ParameterType(ValueType::STRING);
            if (!OperatorTable::takes(op, first, second)) return std::nullopt;
            if (OperatorTable::isArithmetic(op) && (first == OperandKind::Float || second == OperandKind::Float)) {
                return ParameterType(ValueType::FLOAT);
            }
            const bool integers = first == OperandKind::Int && second == OperandKind::Int;
            return integers ? Type(ParameterType(ValueType::INT)) : std::nullopt;
        }

        Type unaryType(const nodes::UnaryExpNode& operation, const OperandType& typeOf)
        {
            const Op op = operation.getOperator();
            if (op == Op::NOT) return ParameterType(ValueType::BOOL);
            const Type operand = typeOf(operation.getOperand());
            const bool counts = op == Op::INCREMENT || op == Op::DECREMENT;  // the variable's own type
            return counts || !operand ? operand : ParameterType(numberIn(operand));
        }

        // The type of `c ? first : second`, but for its `?`.
        Type commonType(const ParameterType& first, const ParameterType& second)
        {
            if (first.basicType == ValueType::NULL_TYPE) return second;
            if (second.basicType == ValueType::NULL_TYPE || first.toString() == second.toString()) return first;
            // Objects of two classes, or arrays of two types.
            if (first.basicType == second.basicType) return ParameterType(first.basicType);
            const auto isNumber = [](ValueType type) { return type == ValueType::INT || type == ValueType::FLOAT; };
            const bool numbers = isNumber(first.basicType) && isNumber(second.basicType);
            return numbers ? Type(ParameterType(ValueType::FLOAT)) : std::nullopt;
        }

        Type ternaryType(const nodes::TernaryExpNode& operation, const OperandType& typeOf)
        {
            const Type first = typeOf(operation.getTrueExpression());
            const Type second = typeOf(operation.getFalseExpression());
            if (!first || !second) return std::nullopt;
            Type common = commonType(*nonNull(first), *nonNull(second));
            if (common && (common->basicType == ValueType::OBJECT || common->basicType == ValueType::ARRAY)) {
                common->nullable = first->nullable || second->nullable || first->basicType == ValueType::NULL_TYPE ||
                                   second->basicType == ValueType::NULL_TYPE;
            }
            return common;
        }
    }

    std::optional<ParameterType> operationType(const ast::ASTNode& expression, const OperandType& typeOf,
                                               const OperandKinds& kinds)
    {
        if (const auto* binary = dynamic_cast<const nodes::BinaryExpNode*>(&expression)) {
            return binaryType(*binary, typeOf, kinds);
        }
        if (const auto* unary = dynamic_cast<const nodes::UnaryExpNode*>(&expression)) {
            return unaryType(*unary, typeOf);
        }
        if (dynamic_cast<const nodes::InstanceOfExpression*>(&expression)) return ParameterType(ValueType::BOOL);
        const auto* ternary = dynamic_cast<const nodes::TernaryExpNode*>(&expression);
        return ternary ? ternaryType(*ternary, typeOf) : std::nullopt;
    }
}
