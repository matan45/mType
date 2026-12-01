#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-606: the element type an array literal is built with (the NEW_ARRAY
     * type name), so a literal answers `isClassOf` and casts like `new X[n]`.
     * Literals used to be built as `Object[]` whatever their elements.
     *
     *  1. The target array type, when the literal flows into one (declaration,
     *     argument, reassignment, return, field store) and every statically
     *     known element fits it: `Animal[] a = [new Dog()]` is an Animal[], so
     *     a later `a[1] = new Cat()` still works.
     *  2. Otherwise the elements' common type: all int -> int, int/float ->
     *     float, bool, string, one class or array type -> that type.
     *  3. Otherwise `Object`, as before.
     *
     * Safety rules:
     *  - A primitive element type needs every element statically of that type
     *    (the GC only scans object-typed arrays).
     *  - A generic element type (`Box<Int>`) needs every element to be a
     *    `new` of exactly that type: the runtime compares generic element
     *    names exactly on store.
     *  - Type parameters and unknown names never become element types.
     */
    class ArrayLiteralElementType
    {
    public:
        explicit ArrayLiteralElementType(CompilerContext& context);

        std::string choose(ast::nodes::expressions::ArrayLiteralNode* literal) const;

        // int, float, bool, string: built with primitive storage.
        static bool isPrimitiveElement(const std::string& elementType);

    private:
        CompilerContext& ctx;

        // The element type of the expected array type ("Animal" for an
        // `Animal[]` target), or "" when the target is not an array.
        std::string expectedElementType() const;
        bool fitsTarget(const std::string& elementType,
                        ast::nodes::expressions::ArrayLiteralNode* literal) const;
        std::string fromElements(ast::nodes::expressions::ArrayLiteralNode* literal) const;
        bool elementFits(const std::string& elementType, ast::ASTNode* element) const;
        bool objectElementFits(const std::string& elementType, ast::ASTNode* element) const;
        bool isConcrete(const std::string& typeName) const;
        bool genericElementsMatch(const std::string& elementType,
                                  ast::nodes::expressions::ArrayLiteralNode* literal) const;
        bool isUsable(const std::string& elementType,
                      ast::nodes::expressions::ArrayLiteralNode* literal) const;
        std::string staticClassName(ast::ASTNode* element) const;
        bool nestedLiteralFits(const std::string& elementType,
                               ast::nodes::expressions::ArrayLiteralNode* nested) const;
        bool nestedLiteralsFit(const std::string& elementType,
                               ast::nodes::expressions::ArrayLiteralNode* literal) const;
    };
}
