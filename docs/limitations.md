# mType 1.0.0 Known Limitations

The 1.0.0 release is a stable-core release. The following advanced gaps are documented follow-up work and do not block the release.

## Language Semantics

- Nested classes and nested interfaces are rejected at parse time (`mType/parser/ClassParser.cpp`, `mType/parser/InterfaceParser.cpp`).
- Generic types are invariant on cast: `Container<Dog>` is not assignable to `Container<Animal>` even when `Dog extends Animal`, and a run-time cast between them throws `ClassCastException`. An object created as `new Box<T>()` in generic code records the type argument T stands for in that call; type arguments that are still not known at run time (T not bound by the creating frame, an array created as `new Box<T>[n]`, a cast target written in generic code) are not compared.
- A null check does not narrow a variable that a lambda or nested function in the same body assigns (Kotlin's rule), neither inside the lambda nor in the outer code; a global assigned by a named function is never narrowed inside functions. Copy the value to a local first.
- A lambda's write to a captured local of a function is lost when another lambda is created later in the same function (top-level script code is not affected). Write through an object field instead (`counter.n = counter.n + 1`). Tracked in MYT-622.
- A lambda captures a variable declared in a loop body (or a for-each variable) per iteration. Reassigning such a variable after a lambda captures it, or inside a lambda, is a compile error; the `for (int i ...)` header variable cannot be captured when the loop changes it.
- A value-class method that assigns `this.x` does not change the caller's variable (`p.bump()` leaves `p` as it was); assign the field from outside (`p.x = v` writes the changed copy back into `p`).
- The default `equals` (a class with no `equals` of its own) never treats a field holding a box (`Int`, `String`, ...) or an array as equal, even when both objects hold the same box or array, so such a class is never equal to anything and never matches as a `HashMap` / `HashSet` key. Workaround: write `equals` and `hashCode`. Tracked in MYT-621.
- `isClassOf`-style runtime type checks are conservative in deeply nested generic cases where runtime generic identity cannot be proven precisely.
- Code compiled against a pre-compiled library (`.mtcLib`) gets no type checks on calls to the library's class methods: argument types and a static method's return type are not checked (field types, instance method return types, interface methods and nullability are). Tracked in MYT-613.
- For-each loses the element type when the source expression's static type is `Object`. Affects nested `ArrayList<ArrayList<T>>`, multi-dimensional primitive arrays (`int[][]`), and ternary-result iterables. The compiler rejects with MT-E2007. Workaround: bind the source to a typed local before iterating.

## Standard Library

- A collection holds no `null` elements or keys (`IllegalArgumentException`), and a `HashMap` holding a `null` value cannot snapshot its values with `values()` (the list rejects the `null`). `getValues()` still returns them.
- `Stream.collect` does not infer its result type through a `Stream<T>` receiver: write it on the variable (`List<Int> xs = s.collect(Collectors::toList<Int>());`). Group order in `Collectors::groupingBy` / `toMap` follows `HashMap` and is unspecified.
- The set and list factories the abstract bases use (`AbstractSet.newEmptySet`, `AbstractList.newEmptyList`) are public because a protected method overridden in a subclass cannot be called from its base class at run time. Tracked in MYT-623.

## Runtime and JIT

- JIT specialization is limited to proven hot paths and falls back to interpreter execution for unsupported opcodes.
- Multi-dimensional array sub-rows are views, not owning arrays: `arr[i] = newRow` raises MT-E5005. The single-entry sub-array view cache in `FlatMultiArray` is intentionally narrow.
- Shape-specialized generics have eligibility limits — polymorphic inline-cache entries must all clear the per-entry checks, the combined instruction count must stay within the inline-size budget, and callees that use custom equality / hash dispatch may be excluded.
- Depth-2 OSR inlining can hang on certain stream pipelines. When both an outer `count()`-style loop and an inner iterator's `advance()` loop become hot enough to OSR-compile (roughly when the inner sequence has ~6 or more elements), the depth-2 inlined view of `hasNextElement` can be read as permanently true and the pipeline never terminates. Function-level JIT and depth-1 inlining are unaffected. Workaround: lower `INLINE_DEPTH_LIMIT` to 0 or 1 in `mType/vm/optimization/InlineAnalysis.hpp` to disable depth-2 nested inlining.

## Language Server

- Range formatting is not implemented. The server advertises full-document formatting only (`documentRangeFormattingProvider: false` in `languageserver/src/MTypeLanguageServer.cpp`); `formatRange()` currently delegates to `formatDocument()`.

## Packaging

- GitHub Releases are the only 1.0.0 distribution channel. Prebuilt archives for Windows, Linux, and macOS are published per tag.
- Marketplace publishing (VS Code), MSI, Homebrew, apt, winget, Chocolatey, and Scoop packages are out of scope for 1.0.0.
