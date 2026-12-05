# Changelog

This file summarizes user-visible changes for mType releases.

## Unreleased — collections and streams (MYT-563)

### Migration table

Old names stay as aliases until the breaking release (MYT-583); behaviour changes apply now.

| Area | Before | Now | Story |
|---|---|---|---|
| `null` element or key (all six collections) | printed `Error: ...`, returned `null`/`false` (native-store maps and sets: silent) | `IllegalArgumentException` | MYT-571 |
| `first`/`last`/`pop`/`peek`/`dequeue`/`removeFirst`/`removeLast`/`peekFirst`/`peekLast` on empty | returned `null` (`LinkedList` also printed) | `NoSuchElementException`; use the `...OrNull` variants for `null` | MYT-571, MYT-574 |
| `LinkedList.get`/`set`/`removeAt`/`addAt` out of range, `ArrayList.removeAt` out of range | printed and returned `null`/`false` | `IndexOutOfBoundsException` | MYT-571 |
| Iterator `next()` past the end | printed and returned `null`, or threw a raw string | `NoSuchElementException` | MYT-571 |
| `Stack.remove`, `addLast`, `removeLast`; `ArrayQueue.remove` | stubs | implemented | MYT-571 |
| `Stack.enqueue` | pushed on top | adds to the rear (bottom), as `Deque` documents | MYT-571 |
| `Stack.toArray()` | bottom to top | top to bottom (iterator order) | MYT-571 |
| Stream reuse after an intermediate operation | silently read a drained source | `IllegalStateException` | MYT-572 |
| Stream errors (raw strings, `RuntimeException`) | untyped | `IllegalStateException` / `IllegalArgumentException` / `NoSuchElementException` | MYT-572 |
| `limit(-n)`, `skip(-n)`, `null` function arguments | empty stream / no-op / failed at the terminal | `IllegalArgumentException` when called | MYT-572 |
| `sortedWith` | sorted when called (a `peek` before it fired) | sorts on the first pull | MYT-572 |
| Printing a collection | `ClassName@hash` | `[a, b, c]` / `{k=v}`; `equals`/`hashCode` by content | MYT-573 |
| `empty()` | | `isEmpty()` (alias kept) | MYT-574, MYT-575 |
| `sortWith(Comparator)` | | `sort(Comparator)` (alias kept) | MYT-574 |
| `LinkedList.removeAll(T): int` | | `removeEvery(T)`; `removeAll` now takes an `Iterable<T>` | MYT-574 |
| `LinkedList.addAt(int, T)` | | `insert(int, T)` on every `List` (alias kept) | MYT-574 |
| `LinkedList.subList` | returned `LinkedList<T>` | returns `List<T>` (a copy) | MYT-574 |
| A user class implementing `Collection`, `List`, `Queue`, `Deque` or `Map` | | must also implement the new methods; extending `AbstractCollection`/`AbstractList`/`AbstractMap` provides them | MYT-574, MYT-575 |
| `Stream.sorted()` | always threw | natural order; non-`Comparable` elements throw `ClassCastException` | MYT-576 |
| `String.compareTo` | failed (`LT requires numeric operands`) | lexicographic by byte | MYT-576 |
| A script that declares its own `interface Comparable` and imports `lib/primitives` | compiled | collides with the library's `Comparable<T>` ("Interface 'Comparable' expects 1 type arguments"): rename the local interface | MYT-576 |
| `Float.compareTo` with NaN | 0 against anything | NaN after every number, equal to NaN | MYT-576 |
| Sorting | recursive quicksort, unstable, overflowed on ~10000 sorted elements | stable iterative merge sort | MYT-576 |
| `Stream.min` / `max` / `reduce` | returned `T` (`null` when empty) | return `T?`: a method call on the result needs a `null` check first (assigning it to a plain `T` variable still compiles, MYT-624) | MYT-577 |

### Additions

- Collections: `forEach`, `removeIf`, `addRange`, `containsAll`, `removeAll`, `retainAll`, `stream()` on `Collection`; `insert`, `subList`, `sort`, `firstOrNull`, `lastOrNull` on `List`; `peekOrNull`, `peekFirstOrNull`, `peekLastOrNull`; `ArrayList(int initialCapacity)`; abstract bases `AbstractCollection`, `AbstractList`, `AbstractSet`, `AbstractMap`.
- Maps: `getOrDefault`, `putIfAbsent`, `computeIfAbsent`, `computeIfPresent`, `merge`, `forEachEntry`, `keys()`, `values()`, `entries()`; `BiConsumer`.
- Ordering: `Int`/`Float`/`String`/`Bool` implement `Comparable`; `Comparators`.
- Streams: `findFirst`, `fold`, `minBy`, `maxBy`, `sumInt`, `sumFloat`, `average`, `joinToString`, `collect` with `Collector`/`Collectors`, `takeWhile`, `dropWhile`, `distinctBy`, `sortedBy`, `zip`, `chunk`, `iterator()`, `Streams::concat`/`iterate`/`generate`; `distinct` compares with `equals`/`hashCode`.
- Exceptions: `NoSuchElementException`, `IllegalStateException`, `UnsupportedOperationException`.

### Engine fixes found by this work

- A `finally` block that calls a method kept or lost its pending exception depending on code layout; it now always rethrows it in its own frame (MYT-572).
- JIT: `a < b && x` with a boxed right operand returned a stale value after tier-up (MYT-572).
- The cycle collector freed live objects referenced from two fields through one Value bridge, such as doubly linked nodes (MYT-573).
- A value of an interface type now widens to `Object` (MYT-573).
- Field access no longer slows with each superclass (MYT-573).
- The JIT now compiles functions that contain `throw` (MYT-625). Before, any such function stayed in the interpreter, and the fail-loud collections put a `throw` into most hot library methods (`list_iface_iteration_hot` ran 2× slower under the JIT). Loop OSR still leaves loops that contain `throw` to the interpreter.
- The bytecode peephole pass is no longer quadratic in program size, which cuts the compile time of large import closures.
- Peephole jump threading no longer walks a jump cycle for the whole program length when the cycle doesn't pass through its start. Native functions' metadata had uninitialized instruction counts, which made that walk happen on some runs and not others. A script importing `ArrayList` now compiles in ~98 ms cold instead of 90–160 ms.

## v1.1.0

### Language and Runtime

- Stable-core release of the mType programming language: a statically typed, class-based language with interfaces, generics, pattern matching, nullable types, and value classes.
- Bytecode compilation and stack-based VM execution replace the older tree-walking runtime model.
- Optional x86-64 JIT support via AsmJit for hot-path execution, with `--no-jit` available for diagnostics and regression testing.
- Async / await support through `Promise<T>` and the VM event loop.
- Runtime reflection, annotations, and FFN native bindings for C++ integration.

### Build and Project Tooling

- `.mtproj` project files support include/exclude patterns, output paths, import search paths, aliases, and dependencies.
- `.mtworkspace` files support multi-project workspace builds.
- `.mtc` bytecode output is available with `mType --compile`.
- `.mtcLib` library packaging is available with `mType --build --lib`.
- Native executable builds are available with `mType --build --exe`, using the `mtype-launcher` binary to embed bytecode.
- GUI/windowed executable builds are supported with `mType --build --exe --gui`.

### Package Management

- Added `mtpm`, the mType package manager CLI.
- Package dependencies can be declared in `.mtproj` and installed into `mt_modules/`.
- Git-based package sources are supported through `github:owner/repo` shorthand or full git URLs.
- Package manifests use `mtpkg.json`, with support for package name, version, source directory, optional `.mtcLib` path, and dependency metadata.
- Local package publishing is available with `mtpm publish`; `MTYPE_REGISTRY` can override the local registry location.
- A central public package registry is not included in this release and remains planned future work.

### Developer Tooling

- Standalone C++ language server with completion, hover, diagnostics, references, semantic tokens, formatting, code actions, code lens, signature help, and path completion.
- VS Code extension source with LSP integration, debugger support, syntax highlighting, themes, formatting, run commands, and package-manager commands.
- Java mType editor repository linked from the README: https://github.com/matan45/mtype-code-editor.

### Standard Library and Tests

- Standard library coverage for core primitives, collections, streams, exceptions, math, networking, JSON, reflection, and testing.
- Built-in `mtest` framework for language-level tests.
- Large fixture suite covering language features, runtime behavior, package management, libraries, native bindings, and executable builds.

### Distribution and Known Limitations

- Prebuilt release archives are distributed through GitHub Releases.
- Marketplace publishing, MSI/Homebrew/apt/winget/Chocolatey/Scoop installers, and a central package registry are outside the v1.1.0 release scope.
- Advanced limitations are documented in `docs/limitations.md`.
