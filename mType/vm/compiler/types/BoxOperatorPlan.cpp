#include "BoxOperatorPlan.hpp"
#include "TypeInferenceEngine.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"

namespace vm::compiler::types
{
    std::string boxOfPrimitive(value::ValueType type)
    {
        switch (type)
        {
        case value::ValueType::INT: return "Int";
        case value::ValueType::FLOAT: return "Float";
        case value::ValueType::BOOL: return "Bool";
        case value::ValueType::STRING: return "String";
        default: return "";
        }
    }

    bool isBoxClass(const std::string& className)
    {
        return className == "Int" || className == "Float" || className == "Bool" || className == "String";
    }

    namespace
    {
        using Op = token::TokenType;

        // The box class of a primitive literal on the left of a box; "" if it
        // is not one (a string literal concatenates instead).
        std::string boxOfLeftLiteral(ast::ASTNode* left)
        {
            if (dynamic_cast<ast::IntegerNode*>(left)) return "Int";
            if (dynamic_cast<ast::FloatNode*>(left)) return "Float";
            if (dynamic_cast<ast::BoolNode*>(left)) return "Bool";
            return "";
        }

        // Only simple right operands take part (a call result does not).
        bool isSimpleRightOperand(ast::ASTNode* right, value::ValueType rightType)
        {
            if (rightType == value::ValueType::OBJECT)
            {
                return dynamic_cast<ast::VariableNode*>(right) || dynamic_cast<ast::NewNode*>(right) ||
                       dynamic_cast<ast::MemberAccessNode*>(right) ||
                       dynamic_cast<ast::SuperMemberAccessNode*>(right) ||
                       dynamic_cast<ast::nodes::expressions::IndexAccessNode*>(right) ||
                       dynamic_cast<ast::BinaryOpNode*>(right);
            }
            return dynamic_cast<ast::IntegerNode*>(right) || dynamic_cast<ast::FloatNode*>(right) ||
                   dynamic_cast<ast::BoolNode*>(right) || dynamic_cast<ast::StringNode*>(right);
        }

        std::string methodFor(Op op, const std::string& boxClass)
        {
            switch (op)
            {
            case Op::PLUS: return boxClass == "String" ? "concat" : "add";
            case Op::MINUS: return "subtract";
            case Op::MULTIPLY: return "multiply";
            case Op::DIVIDE: return "divide";
            case Op::MODULO: return "modulo";
            case Op::LESS: return "lessThan";
            case Op::LESS_EQUALS: return "lessThanOrEqual";
            case Op::GREATER: return "greaterThan";
            case Op::GREATER_EQUALS: return "greaterThanOrEqual";
            default: return "";
            }
        }

        bool isOrderingComparison(Op op)
        {
            return op == Op::LESS || op == Op::GREATER || op == Op::LESS_EQUALS || op == Op::GREATER_EQUALS;
        }

        bool isArithmetic(Op op)
        {
            return op == Op::PLUS || op == Op::MINUS || op == Op::MULTIPLY || op == Op::DIVIDE || op == Op::MODULO;
        }

        value::ValueType numericOfBox(const std::string& className)
        {
            if (className == "Int") return value::ValueType::INT;
            if (className == "Float") return value::ValueType::FLOAT;
            return value::ValueType::VOID;
        }
    }

    bool BoxOperatorPlan::isEquality(token::TokenType op)
    {
        return op == Op::EQUALS || op == Op::NOT_EQUALS;
    }

    std::optional<BoxOperatorPlan> BoxOperatorPlan::of(const TypeInferenceEngine& inference,
                                                       ast::ASTNode* left, ast::ASTNode* right, token::TokenType op)
    {
        const value::ValueType leftType = inference.inferExpressionType(left);
        const value::ValueType rightType = inference.inferExpressionType(right);

        BoxOperatorPlan plan;
        if (leftType == value::ValueType::OBJECT)
        {
            plan.boxClass = inference.inferExpressionClassName(left);
        }
        else
        {
            // A primitive left operand takes part only as a literal facing a
            // box: `2 * 3` stays primitive, and a string on the left of `+`
            // concatenates.
            if (rightType != value::ValueType::OBJECT || (leftType == value::ValueType::STRING && op == Op::PLUS))
            {
                return std::nullopt;
            }
            plan.boxClass = boxOfLeftLiteral(left);
            plan.boxLeft = true;
        }
        if (!isBoxClass(plan.boxClass) || !isSimpleRightOperand(right, rightType))
        {
            return std::nullopt;
        }

        const std::string rightClass = rightType == value::ValueType::OBJECT
            ? inference.inferExpressionClassName(right) : boxOfPrimitive(rightType);
        // Operands of two box classes are not a box call (they are unboxed).
        if (rightClass != plan.boxClass)
        {
            return std::nullopt;
        }
        plan.methodName = methodFor(op, plan.boxClass);
        // A Bool has no add(), a Float no modulo(): the operator then does what
        // it does with the primitives.
        if (plan.methodName.empty() || !inference.hasInstanceMethod(plan.boxClass, plan.methodName, 1))
        {
            return std::nullopt;
        }
        plan.boxRight = rightType != value::ValueType::OBJECT;
        return plan;
    }

    value::ValueType BoxOperatorPlan::checkedOperand(value::ValueType type, const std::string& className,
                                                     value::ValueType otherType, const std::string& otherClassName,
                                                     token::TokenType op)
    {
        if (type != value::ValueType::OBJECT || (className != "Bool" && className != "String"))
        {
            return type;
        }
        const bool otherIsBool = otherType == value::ValueType::BOOL ||
                                 (otherType == value::ValueType::OBJECT && otherClassName == "Bool");
        const bool isText = op == Op::PLUS && !(className == "Bool" && otherIsBool);
        if (!isArithmetic(op) || isText)
        {
            return type;
        }
        return className == "Bool" ? value::ValueType::BOOL : value::ValueType::STRING;
    }

    value::ValueType BoxOperatorPlan::unboxedOperand(value::ValueType type, const std::string& className,
                                                     value::ValueType otherType, const std::string& otherClassName,
                                                     token::TokenType op)
    {
        if (type != value::ValueType::OBJECT)
        {
            return type;
        }
        const value::ValueType numeric = numericOfBox(className);
        const bool otherIsNumber = otherType == value::ValueType::INT || otherType == value::ValueType::FLOAT;
        const bool otherIsNumericBox =
            otherType == value::ValueType::OBJECT && numericOfBox(otherClassName) != value::ValueType::VOID;
        if (numeric != value::ValueType::VOID &&
            (isOrderingComparison(op) || (isEquality(op) && otherIsNumber) ||
             (isArithmetic(op) && (otherIsNumber || otherIsNumericBox))))
        {
            return numeric;
        }
        // MYT-611: `flag == b` and `name == s`, a box against its primitive.
        if (isEquality(op))
        {
            if (className == "Bool" && otherType == value::ValueType::BOOL)
            {
                return value::ValueType::BOOL;
            }
            if (className == "String" && otherType == value::ValueType::STRING)
            {
                return value::ValueType::STRING;
            }
        }
        return type;
    }
}
