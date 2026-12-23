#pragma once

#include <memory>

namespace runtimeTypes::klass { class ClassDefinition; }

namespace mtype::lsp::analysis
{
    inline constexpr const char* kArrayClassName = "Array";

    // MYT-496 — the members an array receiver (`Foo[] a; a.`) really has.
    //
    // An array has one member of its own: `length` (ClassCompiler_Member.cpp
    // compiles it to ARRAY_LENGTH). It has no parent class, so this class is a
    // hierarchy root; Object's methods, callable on it since MYT-723, are
    // added by TypeHierarchy::methods() as for an interface.
    //
    // TypeHierarchy::findClass returns it for any array spelling ("Foo[]",
    // "Box<Int>[]", "int[][]"). Never registered, built once (function-local
    // static) and never mutated, so it is safe to share across documents —
    // the same contract as implicitObjectClass().
    std::shared_ptr<const runtimeTypes::klass::ClassDefinition> implicitArrayClass();
}
