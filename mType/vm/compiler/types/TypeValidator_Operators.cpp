#include "TypeValidator.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// MYT-755: what an operator takes. The rules are OperatorTable's; only `==` and
// `!=` also depend on how two classes are related.
namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;
    using Op = token::TokenType;

    OperandKinds TypeValidator::operandKinds() const
    {
        return OperandKinds(*environment, [this](const std::string& name) -> std::optional<std::vector<std::string>> {
            if (!isTypeParameterInScope(name)) return std::nullopt;
            return boundsOfTypeParameter(name);
        });
    }

    bool TypeValidator::isEqualityComparable(value::ValueType leftType, const std::string& leftClassName,
                                             value::ValueType rightType, const std::string& rightClassName) const
    {
        const OperandKinds kinds = operandKinds();
        const OperandKind left = kinds.of(leftType, leftClassName);
        const OperandKind right = kinds.of(rightType, rightClassName);
        if (left == OperandKind::Null || right == OperandKind::Null || leftType == value::ValueType::VOID ||
            rightType == value::ValueType::VOID)
        {
            return true;
        }
        if (OperatorTable::isPrimitive(left) && OperatorTable::isPrimitive(right))
        {
            return left == right || (OperatorTable::isNumber(left) && OperatorTable::isNumber(right));
        }
        if (leftType == value::ValueType::OBJECT && rightType == value::ValueType::OBJECT)
        {
            // MYT-612: related references (Java's rule).
            return leftClassName == rightClassName || referencesComparable(leftClassName, rightClassName);
        }
        return leftType == rightType;
    }

    std::string TypeValidator::binaryOperatorText(token::TokenType op)
    {
        switch (op) {
            case token::TokenType::PLUS: return "+";
            case token::TokenType::MINUS: return "-";
            case token::TokenType::MULTIPLY: return "*";
            case token::TokenType::DIVIDE: return "/";
            case token::TokenType::MODULO: return "%";
            case token::TokenType::AND: return "&&";
            case token::TokenType::OR: return "||";
            case token::TokenType::BITWISE_AND: return "&";
            case token::TokenType::BITWISE_OR: return "|";
            case token::TokenType::BITWISE_XOR: return "^";
            case token::TokenType::LEFT_SHIFT: return "<<";
            case token::TokenType::RIGHT_SHIFT: return ">>";
            // MYT-611: comparisons used to print as 'operator'.
            case token::TokenType::LESS: return "<";
            case token::TokenType::GREATER: return ">";
            case token::TokenType::LESS_EQUALS: return "<=";
            case token::TokenType::GREATER_EQUALS: return ">=";
            case token::TokenType::EQUALS: return "==";
            case token::TokenType::NOT_EQUALS: return "!=";
            default: return "operator";
        }
    }

    std::string TypeValidator::operandText(value::ValueType type, const std::string& className)
    {
        return type == value::ValueType::NULL_TYPE ? "null"
            : className.empty() ? TypeConversionUtils::getTypeDisplayName(type) : className;
    }

    void TypeValidator::validateBinaryOperation(value::ValueType leftType, const std::string& leftClassName,
                                                value::ValueType rightType, const std::string& rightClassName,
                                                token::TokenType op, const ast::SourceLocation& location) const
    {
        // Of `&&` and `||` ConditionCompiler names the operand, and says what to
        // write instead of an object.
        const bool isLogical = op == Op::AND || op == Op::OR;
        const bool hasNull = leftType == value::ValueType::NULL_TYPE || rightType == value::ValueType::NULL_TYPE;
        if (isLogical && !hasNull && (leftType == value::ValueType::OBJECT || rightType == value::ValueType::OBJECT))
        {
            return;
        }
        const OperandKinds kinds = operandKinds();
        const OperandKind left = kinds.of(leftType, leftClassName);
        const OperandKind right = kinds.of(rightType, rightClassName);
        const bool isTaken = OperatorTable::isEquality(op)
            ? isEqualityComparable(leftType, leftClassName, rightType, rightClassName)
            : OperatorTable::takes(op, left, right);
        if (isTaken)
        {
            return;
        }
        const std::string leftText = operandText(leftType, leftClassName);
        const std::string rightText = operandText(rightType, rightClassName);
        std::string message =
            "Invalid operation: cannot apply '" + binaryOperatorText(op) + "' to " + leftText + " and " + rightText;
        if (left == OperandKind::MaybeNumber || right == OperandKind::MaybeNumber)
        {
            message += ". " + (left == OperandKind::MaybeNumber ? leftText : rightText) +
                       " may or may not be a number: cast it, as in '(Int) x'" +
                       (op == Op::PLUS ? ", or join texts, as in '\"\" + x'" : "");
        }
        throw errors::TypeException(message, location);
    }
}
