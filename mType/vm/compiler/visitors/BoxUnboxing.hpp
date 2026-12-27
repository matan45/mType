#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::visitors
{
    /**
     * PHASE 4 / MYT-649: box -> primitive unboxing at the bytecode level.
     *
     * The type rule (TypeValidator::validateAssignment, ParameterValidator)
     * lets a box (Int, Float, Bool, String) into a slot of its primitive. The
     * slot must then hold the primitive, not the box: every place that stores
     * into a primitive slot calls this right after the value is compiled (it
     * is on top of the stack), and `getValue()` is emitted when the value's
     * static type is the matching box. Before MYT-649 only declarations and
     * reassignments of variables unboxed; a field, an array element or a
     * method argument kept the box (`h.name == "hello"` was false).
     *
     * A field may name a box class that no import loads: its type is not
     * checked. Such a field holds the primitive, so there is nothing to do.
     *
     * A value whose type is a type parameter that nothing binds is converted
     * when the program runs (OpenValueCheck).
     */
    class BoxUnboxing
    {
    public:
        // Whether the box class (by its name) exists here.
        static bool isLoaded(const CompilerContext& ctx, const std::string& boxName);

        // Unboxes when `targetType` is a primitive and `valueClassName` (the
        // value's static class, as the caller's type check saw it) is its box.
        static void unboxTo(CompilerContext& ctx, value::ValueType targetType, ast::ASTNode* value,
                            value::ValueType valueType, const std::string& valueClassName);

        // Same, inferring the value's static type and class.
        static void unboxTo(CompilerContext& ctx, value::ValueType targetType, ast::ASTNode* value);

        // Same, for a declared type name ("string", "int?"). An empty or
        // non-primitive name does nothing.
        static void unboxTo(CompilerContext& ctx, const std::string& targetTypeName, ast::ASTNode* value);

        // MYT-721: the other way: wraps the primitive just compiled when
        // `targetTypeName` is its box ("Int", "Int?"). False when it is not.
        static bool boxTo(CompilerContext& ctx, const std::string& targetTypeName, ast::ASTNode* value);

        // Unconditionally wraps the primitive just compiled from `value`.
        static void emitBox(CompilerContext& ctx, const std::string& boxName, ast::ASTNode* value);

        // Unconditionally emits `getValue()` on the value just compiled from `value`.
        static void emitGetValue(CompilerContext& ctx, ast::ASTNode* value);

        // Same for a box that may be null at run time: null stays null.
        static void emitGetValueOrNull(CompilerContext& ctx, ast::ASTNode* value);
    };
}
