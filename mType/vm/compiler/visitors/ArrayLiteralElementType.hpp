#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>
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
     *  - An element type that names a type parameter (`T`, `Box<T>`) is looked
     *    up when the literal is built. Rows of a `T[][]` must be written in
     *    place: a `T[]` value may be an `Object[]`, which it does not take.
     *  - Unknown names never become element types.
     */
    class ArrayLiteralElementType
    {
    public:
        explicit ArrayLiteralElementType(CompilerContext& context);

        std::string choose(ast::nodes::expressions::ArrayLiteralNode* literal) const;

        // MYT-612: whether a literal flowing into `targetArrayType` is built
        // as that type (choose()'s first rule: every element fits it). Its
        // static type is then the target's, so `Animal[] a = [dog, cat]` and
        // `Object[] g = [[1, 2], [x]]` compile; they were typed from their
        // first element and rejected.
        bool takesTargetType(const std::string& targetArrayType,
                             ast::nodes::expressions::ArrayLiteralNode* literal) const;

        // int, float, bool, string: built with primitive storage.
        static bool isPrimitiveElement(const std::string& elementType);

        // MYT-611: an element that provably cannot be stored in the literal's
        // target array type.
        struct Mismatch
        {
            std::string expected;  // the element type at the failing position
            std::string actual;    // the element's static type
            std::string index;     // "1"; "[1][0]" inside a nested literal
        };

        // The first element of `literal`, at any depth, whose static type is
        // known and does not fit `targetArrayType` (`int[][] g = [[1], [obj]]`
        // used to compile: a literal was typed from its first element only).
        // An element of unknown type, a type parameter (in scope, or one of
        // `openTypeParameters`: a callee's own) and an `Object` slot never
        // mismatch. Box and interface slots are left to the assignment check.
        std::optional<Mismatch> findMismatch(
            const std::string& targetArrayType,
            ast::nodes::expressions::ArrayLiteralNode* literal,
            const std::unordered_set<std::string>* openTypeParameters = nullptr) const;

    private:
        CompilerContext& ctx;

        std::optional<Mismatch> mismatchIn(const std::string& arrayType,
                                           ast::nodes::expressions::ArrayLiteralNode* literal,
                                           const std::unordered_set<std::string>* openTypeParameters,
                                           std::vector<size_t>& path) const;
        // The element's static type when it is known and cannot be stored as
        // `elementType`; "" when it fits or nothing is proven.
        std::string provenMisfit(const std::string& elementType, ast::ASTNode* element) const;

        // The element type of the expected array type ("Animal" for an
        // `Animal[]` target), or "" when the target is not an array.
        std::string expectedElementType() const;
        bool mayHoldNull(ast::nodes::expressions::ArrayLiteralNode* literal) const;
        bool fitsTarget(const std::string& elementType,
                        ast::nodes::expressions::ArrayLiteralNode* literal) const;
        std::string fromElements(ast::nodes::expressions::ArrayLiteralNode* literal) const;
        bool elementFits(const std::string& elementType, ast::ASTNode* element) const;
        bool objectElementFits(const std::string& elementType, ast::ASTNode* element) const;
        // Whether every name in `typeName` is a known type, none a type parameter.
        bool isConcrete(const std::string& typeName) const;
        bool namesTypes(const std::string& typeName, bool allowTypeParameters) const;
        bool typeParameterRowsMatch(const std::string& elementType,
                                    ast::nodes::expressions::ArrayLiteralNode* literal) const;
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
