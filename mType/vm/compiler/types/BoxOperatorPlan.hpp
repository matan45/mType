#pragma once
#include <optional>
#include <string>
#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../token/TokenType.hpp"
#include "../../../value/ValueType.hpp"

namespace ast
{
    class ASTNode;
}

namespace vm::compiler::types
{
    class TypeInferenceEngine;

    // The box class a value of a primitive type is boxed into; "" if none.
    std::string boxOfPrimitive(value::ValueType type);
    bool isBoxClass(const std::string& className);

    /**
     * MYT-612: one rule, shared by code generation
     * (ExpressionCompiler::tryEmitOperatorOverloading) and type inference
     * (TypeInferenceEngine::tryBinaryOperatorOverload), for when a binary
     * operator on boxes (Int, Float, Bool, String) is a call of the box's
     * method (`a + b` -> `a.add(b)`; not `==` and `!=`, which take null), and
     * for which box operands of any other binary operator are unboxed. The two
     * used to disagree: `intVar + boxedInt` was inferred as an `Int` (an
     * overload) while the compiler emitted a primitive add.
     */
    struct BoxOperatorPlan
    {
        std::string boxClass;    // the receiver's box class
        std::string methodName;  // add, subtract, ..., lessThan, ...
        bool boxLeft = false;    // a primitive literal on the left is boxed first
        bool boxRight = false;   // a primitive literal on the right is boxed first

        // The call `left op right` compiles to, if any: the left operand is a
        // box (or a primitive literal facing a box), the right one is a
        // variable, field, element, `new`, binary operation or literal of the
        // same box class, and that class has a method for `op`.
        static std::optional<BoxOperatorPlan> of(const TypeInferenceEngine& inference,
                                                 ast::ASTNode* left, ast::ASTNode* right,
                                                 token::TokenType op);

        // The type an operand of a binary operator that is not a box call is
        // compiled as (`getValue()` is called on an unboxed operand; one of
        // `==` and `!=` may be null and then stays null):
        //  - an Int or Float box is its int or float in an ordering
        //    comparison, facing a number in `==` / `!=` (MYT-609, MYT-611),
        //    and facing a number or another Int/Float box in + - * / %
        //    (MYT-612);
        //  - a Bool or String box facing its primitive in `==` / `!=` is it.
        // Any other operand keeps its type.
        static value::ValueType unboxedOperand(value::ValueType type, const std::string& className,
                                               value::ValueType otherType, const std::string& otherClassName,
                                               token::TokenType op);

        // The type `+ - * / %` is checked with: a Bool or String object has no
        // operator its primitive lacks, so `flag + flag` and `text - text` are
        // the errors they are for a bool and a string. Not a `+` that makes a
        // text of the object.
        static value::ValueType checkedOperand(value::ValueType type, const std::string& className,
                                               value::ValueType otherType, const std::string& otherClassName,
                                               token::TokenType op);

        // `==` and `!=`: the operators that compare null instead of failing on it.
        static bool isEquality(token::TokenType op);
    };
}
