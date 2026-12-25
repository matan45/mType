#pragma once
#include <string>
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"

namespace vm::compiler::visitors
{
    struct CompilerContext;

    /**
     * MYT-749: an element of an `Int[]` that nobody has set is no Int. To read
     * it is a NullPointerException (ARRAY_GET with the element type as its
     * operand), except where the reader takes null: a variable, field, parameter
     * or result declared `Int?`, `==`, `?.`, the `+` of a text, `print`.
     * An `Int?[]` and a `T[]` may hold null, and a primitive element has a
     * default, so those reads are not checked.
     */
    class ElementRead
    {
    public:
        // Says, before `value` is compiled, whether what reads it takes null.
        // Concerns an element, and a branch of a conditional that is one.
        static void setTakesNull(ast::ASTNode* value, bool takesNull);

        // Compiles the array of `array[index]`. One that may be null is
        // refused, as the receiver of a member is.
        static void compileArray(CompilerContext& ctx, ast::ASTNode* array);

        // Emits the read of `element`; its array and index are on the stack.
        static void emit(CompilerContext& ctx, const ast::nodes::expressions::IndexAccessNode* element,
                         ast::ASTNode* site);
        static void emit(CompilerContext& ctx, const std::string& elementType, bool takesNull, ast::ASTNode* site);

        // The element type of an array expression ("Int[]" -> "Int",
        // "Int?[]" -> "Int?"), or "" when it is not known.
        static std::string elementType(CompilerContext& ctx, ast::ASTNode* array);
        static std::string elementType(const std::string& arrayType);
    };
}
