#pragma once
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "../../../token/TokenType.hpp"
#include "../../../value/ValueType.hpp"

namespace environment
{
    class Environment;
}

namespace vm::compiler::types
{
    // MYT-755: what a value is to an operator, however its type is spelled.
    enum class OperandKind
    {
        Unknown,      // a type that is not known here; it proves nothing
        Null,
        Int,          // int, Int, and a type parameter bounded by Int; the same for the next three
        Float,
        Bool,
        Text,         // string, String
        Object,       // an object that is never a number; `+` makes a text of it
        Reference,    // an array: an operand of `+` only beside a text
        MaybeNumber   // an Object, a type parameter or an interface behind which a number may be
    };

    // The kind of an operand from its static type.
    class OperandKinds
    {
    public:
        // The bounds of a type parameter in scope, none for `<T>`; nullopt when
        // the name is no type parameter in scope.
        using BoundsOf = std::function<std::optional<std::vector<std::string>>(const std::string&)>;

        OperandKinds(const environment::Environment& environment, BoundsOf boundsOf);

        // `className` counts for an object only.
        OperandKind of(value::ValueType type, const std::string& className) const;

        // The class an operator reads a value of type `typeName` as: Int for a
        // `T extends Int`, any other type unchanged.
        std::string readAs(const std::string& typeName) const;

    private:
        OperandKind ofClass(const std::string& typeName, int depth) const;
        bool isImplementedByNumber(const std::string& name) const;

        const environment::Environment& environment;
        BoundsOf boundsOf;
    };

    // The operand kinds each operator takes. The compiler and the language
    // server ask this table; `==` and `!=` depend on how two classes are related
    // (TypeValidator::isEqualityComparable).
    class OperatorTable
    {
    public:
        static bool takes(token::TokenType op, OperandKind left, OperandKind right);
        static bool takes(token::TokenType unaryOp, OperandKind operand);

        // Whether `left + right`, which the table takes, is a text.
        static bool joinsTexts(OperandKind left, OperandKind right);

        static bool isNumber(OperandKind kind);
        static bool isPrimitive(OperandKind kind);  // or its box
        static bool isArithmetic(token::TokenType op);
        static bool isEquality(token::TokenType op);  // null equals only null; the others fail on it
        static bool isOrdering(token::TokenType op);
        static bool isBitwise(token::TokenType op);
    };
}
