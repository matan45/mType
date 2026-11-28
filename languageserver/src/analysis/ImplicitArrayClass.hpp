#pragma once

#include <memory>

namespace runtimeTypes::klass { class ClassDefinition; }

namespace mtype::lsp::analysis
{
    inline constexpr const char* kArrayClassName = "Array";

    // MYT-496 — the members an array receiver (`Foo[] a; a.`) really has.
    //
    // The compiler accepts exactly one member on an array: `length`
    // (ClassCompiler_Member.cpp compiles it to ARRAY_LENGTH). Object's
    // methods are NOT callable directly — `int[] a; a.toString()` fails with
    // MT-E2007 "Class or interface 'int[]' not found" (probed 2026-11-27,
    // JIT and --no-jit, with and without importing Object.mt); the runtime
    // intercept in ObjectExecutor_MethodsDispatch.cpp is only reachable
    // through an `Object`-typed slot. So, like interfaces (TypeHierarchy.hpp),
    // arrays do not reach Object: this class is a hierarchy root.
    //
    // TypeHierarchy::findClass returns it for any array spelling ("Foo[]",
    // "Box<Int>[]", "int[][]"). Never registered, built once (function-local
    // static) and never mutated, so it is safe to share across documents —
    // the same contract as implicitObjectClass().
    std::shared_ptr<const runtimeTypes::klass::ClassDefinition> implicitArrayClass();
}
