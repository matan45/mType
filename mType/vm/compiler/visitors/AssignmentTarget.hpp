#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include "../../../value/ValueType.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-608/609: what an untyped `name = value` stores to, resolved once by
     * StatementCompiler::resolveAssignmentTarget and used for the type check,
     * the conversions and the store. They used to look the name up three
     * different ways: a typed declaration could be checked against a global
     * of the same name, and a primitive variable was never checked.
     */
    struct AssignmentTarget
    {
        enum class Kind
        {
            StaticField,  // `C::f`
            Local,        // a variable of the current frame (a lambda's captured copies included)
            Field,        // a field of the current class or of an ancestor
            Global,       // a global variable
            NewLocal,     // no such name, inside a function: declares a type-inferred local
            Undeclared    // no such name at global scope: an error
        };

        Kind kind = Kind::Undeclared;
        // Local and Global: the declared type and class (VOID: an untyped variable).
        value::ValueType type = value::ValueType::VOID;
        std::string className;
        bool nullable = true;
        size_t relativeSlot = SIZE_MAX;  // Local

        // An existing variable, whose declared type the value is checked against.
        bool isVariable() const { return kind == Kind::Local || kind == Kind::Global; }

        // The type the value is checked against: a variable with a class name
        // is an object one (as the check always treated it); VOID is unknown.
        value::ValueType checkedType() const
        {
            return type == value::ValueType::VOID && !className.empty() ? value::ValueType::OBJECT : type;
        }
    };
}
