#include "OperandKind.hpp"
#include <utility>
#include "SupertypeProjector.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;
    using Op = token::TokenType;

    namespace
    {
        // `T extends U`, `U extends V`, ...; code being typed may hold a cycle.
        constexpr int MAX_BOUND_DEPTH = 16;

        std::optional<OperandKind> kindOfBox(const std::string& name)
        {
            if (name == "Int") return OperandKind::Int;
            if (name == "Float") return OperandKind::Float;
            if (name == "Bool") return OperandKind::Bool;
            if (name == "String") return OperandKind::Text;
            return std::nullopt;
        }

        const char* boxOfKind(OperandKind kind)
        {
            switch (kind)
            {
            case OperandKind::Int: return "Int";
            case OperandKind::Float: return "Float";
            case OperandKind::Bool: return "Bool";
            case OperandKind::Text: return "String";
            default: return nullptr;
            }
        }
    }

    OperandKinds::OperandKinds(const environment::Environment& environment, BoundsOf boundsOf)
        : environment(environment), boundsOf(std::move(boundsOf))
    {
    }

    OperandKind OperandKinds::of(value::ValueType type, const std::string& className) const
    {
        switch (type)
        {
        case value::ValueType::INT: return OperandKind::Int;
        case value::ValueType::FLOAT: return OperandKind::Float;
        case value::ValueType::BOOL: return OperandKind::Bool;
        case value::ValueType::STRING: return OperandKind::Text;
        case value::ValueType::NULL_TYPE: return OperandKind::Null;
        case value::ValueType::VOID: return OperandKind::Unknown;
        case value::ValueType::OBJECT: return ofClass(className, 0);
        default: return OperandKind::Reference;
        }
    }

    OperandKind OperandKinds::ofClass(const std::string& typeName, int depth) const
    {
        const std::string declared = TypeConversionUtils::stripNullable(typeName);
        if (TypeConversionUtils::hasArraySuffix(declared)) return OperandKind::Reference;
        const std::string name = TypeConversionUtils::extractBaseTypeName(declared);
        if (name.empty() || depth > MAX_BOUND_DEPTH) return OperandKind::Unknown;
        if (const auto bounds = boundsOf ? boundsOf(name) : std::nullopt)
        {
            for (const std::string& bound : *bounds)
            {
                const OperandKind kind = ofClass(bound, depth + 1);
                if (kind != OperandKind::MaybeNumber && kind != OperandKind::Unknown) return kind;
            }
            return OperandKind::MaybeNumber;
        }
        if (const auto box = kindOfBox(name)) return *box;
        if (::types::BuiltinPromise::isNamedBy(name, &environment)) return OperandKind::Object;
        if (name == "Object") return OperandKind::MaybeNumber;
        if (!environment.findClass(name) && !environment.findInterface(name)) return OperandKind::Unknown;
        return isImplementedByNumber(name) ? OperandKind::MaybeNumber : OperandKind::Object;
    }

    bool OperandKinds::isImplementedByNumber(const std::string& name) const
    {
        const SupertypeProjector supertypes(environment);
        return supertypes.farthest("Int", name) || supertypes.farthest("Float", name);
    }

    std::string OperandKinds::readAs(const std::string& typeName) const
    {
        const std::string name =
            TypeConversionUtils::extractBaseTypeName(TypeConversionUtils::stripNullable(typeName));
        if (!boundsOf || !boundsOf(name)) return typeName;
        const char* box = boxOfKind(ofClass(name, 0));
        return box ? box : typeName;
    }

    bool OperatorTable::isNumber(OperandKind kind)
    {
        return kind == OperandKind::Int || kind == OperandKind::Float;
    }

    bool OperatorTable::isPrimitive(OperandKind kind)
    {
        return isNumber(kind) || kind == OperandKind::Bool || kind == OperandKind::Text;
    }

    bool OperatorTable::isArithmetic(Op op)
    {
        return op == Op::PLUS || op == Op::MINUS || op == Op::MULTIPLY || op == Op::DIVIDE || op == Op::MODULO;
    }

    bool OperatorTable::isEquality(Op op)
    {
        return op == Op::EQUALS || op == Op::NOT_EQUALS;
    }

    bool OperatorTable::isOrdering(Op op)
    {
        return op == Op::LESS || op == Op::GREATER || op == Op::LESS_EQUALS || op == Op::GREATER_EQUALS;
    }

    bool OperatorTable::isBitwise(Op op)
    {
        return op == Op::BITWISE_AND || op == Op::BITWISE_OR || op == Op::BITWISE_XOR ||
               op == Op::LEFT_SHIFT || op == Op::RIGHT_SHIFT;
    }

    bool OperatorTable::joinsTexts(OperandKind left, OperandKind right)
    {
        const auto isText = [](OperandKind kind) { return kind == OperandKind::Text || kind == OperandKind::Object; };
        return isText(left) || isText(right);
    }

    bool OperatorTable::takes(Op op, OperandKind left, OperandKind right)
    {
        if (left == OperandKind::Unknown || right == OperandKind::Unknown) return true;
        if (isBitwise(op)) return left == OperandKind::Int && right == OperandKind::Int;
        if (op == Op::AND || op == Op::OR) return left == OperandKind::Bool && right == OperandKind::Bool;
        if (isNumber(left) && isNumber(right)) return isArithmetic(op) || isOrdering(op);
        if (op != Op::PLUS) return false;
        if (left == OperandKind::Text || right == OperandKind::Text) return true;
        // Beside an object that is never a number the result is a text, also
        // when the other operand may be a number.
        const auto hasText = [](OperandKind kind) {
            return kind != OperandKind::Null && kind != OperandKind::Reference;
        };
        return (left == OperandKind::Object || right == OperandKind::Object) && hasText(left) && hasText(right);
    }

    bool OperatorTable::takes(Op unaryOp, OperandKind operand)
    {
        if (operand == OperandKind::Unknown) return true;
        if (unaryOp == Op::NOT) return operand == OperandKind::Bool;
        if (unaryOp == Op::BITWISE_NOT) return operand == OperandKind::Int;
        return isNumber(operand);
    }
}
