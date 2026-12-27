#pragma once
#include <string>
#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::visitors
{
    struct CompilerContext;

    /**
     * MYT-609: the type a local declared without one (`x = value;` inside a
     * function) takes from its initializer, like `var` in Java and C#: its
     * static type, class (with type arguments) and nullability. Later stores
     * are checked against it, and an int store into a float local is widened.
     *
     * A null initializer has no type to take and is rejected (so is a call
     * returning void, by VoidValueCheck). An initializer the compiler cannot type (an unbound type
     * parameter, an untyped lambda parameter) leaves the local untyped (VOID).
     */
    struct InferredLocalType
    {
        value::ValueType type = value::ValueType::VOID;
        std::string className;
        bool nullable = false;
        std::string openType;  // MYT-752: of an untyped one, when its type is a type parameter that nothing binds

        static InferredLocalType of(CompilerContext& ctx, ast::AssignmentNode* node);
    };
}
