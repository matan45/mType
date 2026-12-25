#pragma once

namespace vm::bytecode
{
    // MYT-752: a type written in bytecode marks the type parameters of the code
    // it stands in: "Box<#T>", "#T[]". A class may have the name of a type
    // parameter, and at run time the text alone does not tell which one is meant.
    // Marked are the operands of BIND_TYPE_ARGS (forwarded values),
    // CAST_TYPEPARAM, INSTANCEOF_TYPEPARAM, NEW_OBJECT, NEW_STACK,
    // NEW_VALUE_OBJECT, NEW_ARRAY and NEW_ARRAY_MULTI, and the interface of a
    // LAMBDA. The first three name a parameter that stands alone without a mark
    // ("T"): there the instruction says that it is one.
    inline constexpr char TYPE_PARAMETER_MARK = '#';
}
