# MYT-562 spike: import-free reflection (`getClass()` and `T::class` without importing `lib/reflect`)

Branch `MYT-659-560-562`, 2026-12-19. The question: what does it cost to make `getClass()` and
`T::class` work with no `import` of `lib/reflect`, so that reflection does not fail because a
library file was not imported?

**Decision: a lazy implicit import from a standard-library root (option O1),** with a better
missing-import diagnostic (O4) shipped first and kept as the fallback when no root is found. The
import that O1 would add costs about 15 ms per process start and only runs in programs that use
reflection. Compiled programs (`.mtc`, `.mtcLib`, `--build --exe`) already need no library at
run time. Follow-up story text at the end (filed as MYT-718).

**Status:** implemented for `getClass()` by MYT-718, which also searches the library folder of files
the program already imports, before the project's search paths. `T::class` waits for MYT-43.

## What is true today (checked in the source)

The ticket's evidence was written on 2026-11-28; parts of it are stale.

- **The gate.** `getClass()` has been a compiler built-in since MYT-547. Without `lib/reflect`,
  `GetClassIntrinsic::requireReflectionLibrary` (`vm/compiler/types/GetClassIntrinsic.cpp`)
  rejects the call. `ScriptAPI_Reflection.cpp:64-65`, named in the ticket, is unrelated code now.
  - The message suggests `import * from "<path to lib>/reflect/Class.mt"`, which is wrong for
    mTypeLib's layout (`core/reflect/Class.mt`; the in-repo mirror is flattened to `reflect/`).
  - The chained form, `f.getClass().getName()`, never reaches that message: it fails first with
    "Class or interface 'Class' not found. Did you forget to import it?" (probe S3 below).
- **`T::class` does not exist yet.** `class` is a keyword token, so
  `ExpressionParser::parseScopeResolution` throws "Expected identifier after '::'". Only the hook
  `ClassMirrors::mirrorFor(type)` is ready. When MYT-43 adds it, it needs the same gate.
- **No prelude, no standard-library location.** Imports resolve (`services/ImportManager_Resolution.cpp`)
  through `@alias` expansion, then the importing file's directory, then the base directory, then the
  `.mtproj` search paths, then the plain path. There is no default library path and no environment
  variable for source imports; `MTCPATH` (`project/mtclib/MtcPathResolver.cpp`) is read for
  `.mtcLib` files only.
- **De-duplication is by canonical path.** `BytecodeCompiler_VisitImports.cpp` skips a resolved
  path it has already compiled, so one file imported through two spellings compiles once. Two
  physical copies of a file are two ASTs: `ClassRegistrar_RegisterSingle.cpp` throws
  `DuplicateDeclarationException` for the second class of the same name.
- **The closure.** `reflect/Class.mt` imports `AccessibleObject.mt`, `Modifier.mt` and nine
  exception files, which import `ReflectiveOperationException`, `RuntimeException` and
  `Exception`: 15 files, 1420 lines, 21 classes, and nothing from `Object.mt` or the primitives.
  All 21 names (`Class`, `Field`, `Method`, `Constructor`, `Parameter`, `Annotation`, `Library`,
  `AccessibleObject`, `Modifier` and 12 exceptions) land in the program's one namespace: a user
  class with any of these names would clash with an implicit import.
- **Projects.** A `.mtproj` build imports its files through a virtual bundle, a temporary `.mt` of
  `import * from` lines (`project/ProjectBuilder_Compile.cpp`): the natural injection point for
  project builds. `exe/annotation-const` reaches `reflect/Class.mt` through a `<SearchPath>`.
- **Language server.** It fakes `Object.getClass(): Class` (`languageserver/src/analysis/ImplicitObjectClass.hpp`)
  and already has an "Add import" quick fix (`handlers/CodeActionHandler.cpp`). Its import
  resolver reads only the project configuration.

## Startup cost (measured)

Probes, run by the HEAD Release exe (`01194ba2`) from a `git archive` export, pinned to the
P-cores, 5 alternating rounds:

| Probe | What it is |
|---|---|
| S0 | `print("hi");` |
| S1 | the `lib/reflect` import, then `print` |
| S2 | the import, then `print(f.getClass().getName())` |
| S2.mtc | S2 compiled with `--compile`, run with `--run-cached` |
| S3 | S2 without the import (today a compile error) |
| S7a / S7b | `reflection_handle_direct_hot` with and without its import line (its direct call uses no reflection) |

**Cold:** wall time of a whole process launch, 31 launches per probe per round (the first
dropped), median per round, then the median of the 5 rounds. **Warm:** `--benchmark` (one
warm-up and 3 measured runs, a fresh interpreter each: lex, parse, imports, compile, run), median
of the 5 round medians. ms; p is an exact two-sided permutation test on the round medians (0.008
is its smallest value).

| | Cold JIT | Cold `--no-jit` | Warm JIT | Warm `--no-jit` |
|---|---:|---:|---:|---:|
| S0 | 8.32 | 8.37 | 0.43 | 0.44 |
| S1 | 23.20 | 23.09 | 13.64 | 13.59 |
| S2 | 23.48 | 23.49 | 13.86 | 13.76 |
| S2.mtc | 9.60 | 9.56 | | |
| S1 − S0: the import | **14.88** (p 0.008) | **14.72** (p 0.008) | **13.21** (p 0.008) | **13.15** (p 0.008) |
| S2 − S2.mtc: compiling it vs loading it | 13.88 | 13.93 | | |
| S7a − S7b | | | 16.81 (p 0.008) | 13.01 (p 0.008) |

- **The import costs about 15 ms per process start** (13 ms of it inside the interpreter), in both
  tiers, and the same whether or not the program then calls `getClass()`.
- **The MYT-560 spike overstated it.** Its "about 350 ms of startup" per benchmark figure is
  contradicted by S7a − S7b: removing the import from `reflection_handle_direct_hot` saves 13–17 ms.
  `docs/spikes/MYT-560-method-handles.md` now carries the correction.
- **A compiled program does not pay it.** S2.mtc loads its 22 classes in about 1.3 ms over S0, and
  it runs from a folder with no `lib` at all: `.mtc`, `.mtcLib` and `--build --exe` output need the
  library only when they are built.
- The absolute cold numbers include a search for an ambient `.mtproj` that walks up from the
  scratch folder (the same for every probe); the differences do not.

## Options

**O1: implicit import from a standard-library root, only when needed (recommended).**
- **Trigger:** before compiling, a scan of the AST finds a `getClass()` call (the test
  `GetClassIntrinsic::isGetClassCall` already makes), later `T::class`. If the program's resolved
  imports do not already hold lib/reflect's `Class` (the test of
  `GetClassIntrinsic::reflectionLibraryLoaded`), the compiler adds an `import * from
  "<root>/reflect/Class.mt"` in front.
- **Root:** the project's search paths and aliases first, then `MTYPE_LIB`, then `<exe dir>/lib`;
  both the `reflect/` and the `core/reflect/` layouts are accepted.
- **De-duplication:** by canonical path, as today. The user's own search paths are tried first, so
  a program that also imports `lib/reflect` gets the same file, compiled once. If the program
  imported standard-library files from one root and the implicit import would come from another,
  one compile error names both roots (two copies would otherwise be a duplicate-class error
  inside a file the user never imported).
- **Name clashes:** checked before compiling; the error names the user's class and suggests a
  rename or an explicit import. A program that does not use reflection is unchanged.
- **Version skew:** the reflection ABI stamp (`StdlibContract.hpp` `reflect::ABI_VERSION`,
  `Class.mt` `REFLECT_ABI`, MYT-555) already stops a mismatched pair before `main`.
- **Cost:** the 15 ms above, only in programs that use reflection; nothing at run time for compiled
  output.
- **Language server:** needs the same injection and a root setting.
- **mTypeLib (MYT-489):** stays the owner of `lib/reflect`; the engine only learns where to find it.
- **Size:** M.

**O2: `lib/reflect` sources embedded in the engine.**
- Needs a generated `.cpp` (MSVC caps string-literal length, so chunked; C++20 has no `#embed`,
  and `premake5.lua` has no resource step).
- Needs a virtual path through `resolvePath`, canonicalization, the path-containment check,
  diagnostics, `DefinitionOrigin` and the language server's go-to-definition.
- The user's own copy on disk is always a second copy, so de-duplication by path cannot work. It
  would need identity by content hash (`mtclib/ContentHash.hpp`, line endings normalised), and the
  user's own exception classes would still clash with the embedded ones.
- The engine would own `lib/reflect` and the exception hierarchy, which redraws the MYT-489 line.
- **Size:** L. Its only gain over O1 is working without any library on disk.

**O3: a prebuilt `reflect.mtcLib`.**
- It would save the compile: S2 − S2.mtc is 13.9 ms.
- Its classes would report `getLibrary() = "reflect"` instead of the main program, which changes
  what `Library` and `Class.getLibrary()` show, and `Library.unload` would become possible on it.
- Two silent paths would mix versions: `LibrarySymbolProvider` skips a class that already exists
  ("first loaded wins"), and so does `ClassRegistrar` for an already registered class.
- It must be rebuilt on every `.mtcLib` format change.
- **Size:** L. Worth it only as a cache, if the 15 ms ever matters.

**O4: today's behaviour with a better diagnostic and packaging.**
- The error gives the exact import spelling, found by probing the search paths, for both the bare
  and the chained `getClass()`; the language server offers it as a quick fix; `--init` adds the
  mTypeLib `<SearchPath>`.
- **Size:** S. It does not meet the user story on its own.

## Recommendation

**O1, lazy,** with O4's diagnostic as its first phase and as the fallback when no root is found.
Not eager: importing always would put 21 names into every program and charge every run 15 ms.
Not O2: it costs more, moves ownership away from mTypeLib, and cannot de-duplicate by path.
Revisit O3 only as a cache.

The decision rule set before measuring held: the cold cost of the import (S1 − S0) is 14.9 ms,
under the 15 ms line for "O1 stands" (over 50 ms would have reopened O3).

## Impact on mTypeLib ownership and versioning (MYT-489)

- mTypeLib keeps owning `lib/reflect` and the exception hierarchy. O1 changes only where the engine
  looks: the root order above. A release that ships mTypeLib beside the exe (`<exe dir>/lib`) makes
  a lone script work with no project file.
- The engine and `lib/reflect` already version together through the reflection ABI stamp; nothing
  new is needed.
- The in-repo mirror (`mType/tests/testFiles/lib`) is flattened (`reflect/`) while mTypeLib uses
  `core/reflect/`. O1 must accept both until the mirror matches mTypeLib.

## Follow-up story (MYT-718)

**Title:** `getClass()` (and `T::class`) work without importing `lib/reflect`

**User story:** As an mType programmer, I want `getClass()`, and `T::class` once MYT-43 lands, to
compile and run without my writing an import of `lib/reflect`, so that reflection does not fail
because a library file was not imported.

**Evidence:** MYT-562 (`docs/spikes/MYT-562-import-free-reflection.md`). The import costs about
15 ms per process start (13 ms warm), only in programs that use reflection; compiled output needs
no library at run time.

**Acceptance criteria:**
1. With no import and a root found, `getClass()` compiles and runs. The root is found in this order:
   the project's search paths and aliases, then `MTYPE_LIB`, then `<exe dir>/lib`. Both the
   `reflect/` and the `core/reflect/` layouts are accepted.
2. A program that uses no reflection gets no implicit import, and its startup stays within noise of
   the control.
3. An explicit import of `lib/reflect` (through either spelling) plus `getClass()` compiles the
   closure once, with no duplicate-class error.
4. Standard-library files imported from two different roots give one compile error naming both.
5. A user class named `Field`, `Method` (any of the 21 names) plus `getClass()` gives a clear clash
   error; the same program without `getClass()` is unchanged.
6. With no root found, the error gives the exact import spelling, for the bare and the chained
   `getClass()`, and the language server offers it as a quick fix.
7. A mismatched engine and `lib/reflect` still fail with the ABI message before `main`.
8. `--build` works without a reflect `<SearchPath>`: `exe/annotation-const` passes without its
   import, and one fixture keeps the explicit import.
9. `.mtc`, `.mtcLib` and `--build --exe` output run with no `lib` present at run time.
10. Language server: completion on `x.getClass().` lists `Class`'s members without the import, and
    its diagnostics match the compiler's.
11. The docs, the `GetClassIntrinsic.hpp` comment and a `bench-baseline.md` entry are updated.

**Size:** M (phase 1, the diagnostic: S). **Relates to:** MYT-43 (`T::class` must use the same
check), MYT-489, MYT-555, MYT-561 (`@Proxyable` and `Proxy.mt` have the same missing-import problem).

## Open questions for the owner

1. Can a release ship mTypeLib at `<exe dir>/lib`? Without some root on disk a lone script still
   fails (with O4's message).
2. What triggers the implicit import: only `getClass()` and `T::class`, or also an unresolved
   `Class::forName`, `Method` or `@Proxyable`?
3. Which layout is the contract, the flattened `reflect/` or mTypeLib's `core/reflect/`? Should
   the in-repo mirror move to mTypeLib's layout?
4. Should the root come from a new `MTYPE_LIB` (and a `.mtproj` element), or reuse `MTCPATH`?
5. Are name clashes only diagnosed, or is namespacing on the roadmap?
