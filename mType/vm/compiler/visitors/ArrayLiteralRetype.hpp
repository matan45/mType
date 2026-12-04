#pragma once
#include <optional>
#include <string>
#include <unordered_set>
#include "../../../ast/ASTNode.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../types/TypeValidator.hpp"

namespace vm::compiler::visitors
{
    struct CompilerContext;

    // MYT-137: target-type-guided array-literal typing. An array literal is
    // typed from its first element (`[new A(), new B()]` is `A[]`), which the
    // strict array-invariance check would reject for a `Shape[]` target. When
    // every element is a `new` expression, each one is validated against the
    // target's element type here and the literal takes the target's type.
    // Any other element shape (variable, call, ...) keeps the inferred type so
    // the regular assignment check still sees every element.
    //
    // Returns the class name the assignment check should use for `value`:
    // `targetClassName` after a successful retype, `valueClassName` otherwise.
    // Throws TypeException when a `new` element does not fit the element type.
    //
    // MYT-611: every element whose static type is known is first checked
    // against the target, at any depth (ArrayLiteralElementType::findMismatch):
    // `int[][] g = [[1, 2], [obj]]` and `int[] a = [1, obj]` used to compile,
    // because a literal was typed from its first element only.
    // `openTypeParameters`: a callee's own type parameters, never a mismatch.
    std::string retypeArrayLiteralForTarget(
        CompilerContext& ctx,
        ast::ASTNode* value,
        const std::string& targetClassName,
        const std::string& valueClassName,
        const ast::SourceLocation& location,
        const std::unordered_set<std::string>* openTypeParameters = nullptr);

    // MYT-602: an array argument follows the assignment rule: MYT-137 strict
    // element invariance and the MYT-600 dimension count. Element types that
    // are type parameters (in scope or the callee's own) stay lenient.
    // Returns the argument's array type when it does not fit `expectedType`;
    // nullopt when it fits or when the argument's array type is unknown.
    std::optional<std::string> mismatchedArrayArgument(
        CompilerContext& ctx,
        ast::ASTNode* argument,
        const std::string& expectedType,
        const std::unordered_set<std::string>* calleeTypeParameters,
        const ast::SourceLocation& location);
}
