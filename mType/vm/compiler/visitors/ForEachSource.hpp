#pragma once
// What the compiler can tell about the source of a for-each loop before it
// picks a loop form (ControlFlowCompiler::compileForEach):
//   - an array            -> counter loop (ARRAY_LENGTH_LOCAL / ARRAY_GET)
//   - an Iterable<X>      -> iterator loop, element type checked against the
//                            loop variable
//   - untyped             -> iterator loop, nothing to check (GET_ITERATOR
//                            takes an array or an object with iterator())

#include <string>
#include "CompilerContext.hpp"

namespace ast { class ASTNode; }

namespace vm::compiler::visitors::foreachSource
{
    // The shapes that mark a source as an array before its type is looked at:
    // an element of an array (`grid[1]`) and a call named toArray(), when the
    // static type is an array type.
    //
    // MYT-619: the shape does not decide when the type says the source is
    // something else. A user `toArray(): ArrayList<Int>` and an element of an
    // `ArrayList<Int>[]` were compiled as array loops and failed at run time
    // with "ARRAY_LENGTH_LOCAL: Invalid array type".
    bool shapeSaysArray(CompilerContext& ctx, ast::ASTNode* collection);

    // MYT-620: one of those two shapes whose static type is unknown: a
    // toArray() call on a receiver typed by a type parameter, an element of an
    // `Object[]`. It used to be compiled as an array loop on the strength of
    // its name, and failed with "ARRAY_LENGTH_LOCAL: Invalid array type" when
    // the value was an Iterable. The iterator loop serves both.
    bool isUntyped(CompilerContext& ctx, ast::ASTNode* collection);

    // MYT-734: the elements of an array of static type `arrayType` are
    // assigned to the loop variable, by the rule of an assignment. They were
    // not checked: `for (Dog d : ints)` compiled. Nothing is checked when the
    // type is unknown.
    void requireArrayElement(CompilerContext& ctx, const std::string& arrayType, ast::ForEachNode* node);

    // Converts the array element on the stack for the loop variable: an int for
    // a float, a box for its primitive.
    void convertArrayElement(CompilerContext& ctx, const std::string& arrayType, ast::ForEachNode* node);

    // The static type of the source; empty when unknown.
    //
    // MYT-620: a call whose return type mentions a type parameter of the
    // class being compiled (`this.all()` returning `ArrayList<T>`) has no
    // inferred class name, because assignment checks treat such a type as
    // unknown. Its declared type still says what it iterates; without it the
    // loop was rejected as a for-each over 'Object'.
    std::string typeName(CompilerContext& ctx, ast::ASTNode* collection);

    // MYT-620: a source typed by a type parameter iterates as the parameter's
    // Iterable bound (`function <T extends Iterable<Int>> walk(T src)`).
    // Returns `sourceType` unchanged when it is not a type parameter in
    // scope. Throws a TypeException at `node` when the parameter has no
    // Iterable bound; that case used to be "class definition not found", as
    // was the bound one.
    std::string iterableBoundOfTypeParameter(CompilerContext& ctx, const std::string& sourceType,
                                             ast::ASTNode* node);

    // A source that may be null needs a check before the loop.
    void requireNonNull(CompilerContext& ctx, ast::ASTNode* source);

    // MYT-735: the elements of an `Iterable<Apple?>` may be null, so the loop
    // variable must be declared `Apple?`. `sourceType` is an array type or an
    // Iterable's; an unknown one is not checked.
    void requireNonNullElement(CompilerContext& ctx, const std::string& sourceType, const ast::ForEachNode& loop);
}
