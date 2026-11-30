#pragma once
#include <string>
#include "../../../ast/ASTNode.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../types/TypeValidator.hpp"

namespace vm::compiler::visitors
{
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
    std::string retypeArrayLiteralForTarget(
        const types::TypeValidator& validator,
        ast::ASTNode* value,
        const std::string& targetClassName,
        const std::string& valueClassName,
        const ast::SourceLocation& location);
}
