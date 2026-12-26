---
title: CLI Reference
sidebar_position: 1
---

# CLI Reference

Full flag list of the `mType` executable, grouped by purpose. `mType --help` prints it in short.

## Run

| Flag | Description |
|---|---|
| `mType <script.mt>` | Run a script file, with the [packages](projects.md#running-with-packages) of the `.mtproj` above it. A compiled `.mtc` file runs the same way. |
| `--debug <script.mt>` | Run with the debugger (breakpoints, stepping). The program ends with its script, with exit code 1 after an error. |
| `--gc-stats <script.mt>` | Run and print GC statistics after execution. |
| `--jit-stats <script.mt>` | Run and print JIT statistics after execution. |
| `--no-jit <script.mt>` | Disable JIT compilation (JIT is on by default). |
| `--jit-threshold=N <script.mt>` | Compile a function on its N-th call (default 100). Works with `--tests` and `--test` too. See [JIT](../architecture/jit.md). |
| `--osr-threshold=N <script.mt>` | Compile a running loop after N iterations (default 500). Works with `--tests` and `--test` too. |
| `--no-stack-scope-release <script.mt>` | Keep the stack-allocated objects of a block until the function returns, not only until the block ends; for comparing speed. |
| `--profile <script.mt>` | Run with the profiler (light mode: function timing). |
| `--profile=full <script.mt>` | Run with full profiler (timing + call graph + opcodes). |
| `--profile-output=json` | Emit profile report as JSON. |

## Compile

| Flag | Description |
|---|---|
| `--compile <script.mt>` | Compile to a `.mtc` bytecode file. Uses the search paths, aliases and packages of the `.mtproj` above the script, as a direct run does. |
| `--run-cached <file.mtc>` | Run a compiled file. The flag may be left out: `mType <file.mtc>` does the same, and takes every option above. |

## Build

| Flag | Description |
|---|---|
| `--build [project.mtproj]` | Compile all files of a project, and write a `.mtc` for each that a run can [start with](projects.md#build). |
| `--build --lib [.mtproj]` | Build into a single `.mtcLib` library file. |
| `--build --exe [.mtproj]` | Build a standalone executable with embedded bytecode. |
| `--build --exe --gui [.mtproj]` | As above, but uses the windowed-subsystem launcher (no console window when launched from Explorer). Windows-only effect; on Linux/macOS behaves the same as `--exe`. |
| `--clean [project.mtproj]` | Delete the output folder; [refuses](projects.md#clean) one outside the project. |

`--build` refuses an option it does not know: `Error: --build has no option '--mtcLib'; it takes --lib, --exe and --gui.`

`--build` and `--compile` print the compiler's warnings, as a run of the script does; a warning does not fail the build. One in a file that several source files import is printed once.

`--build --lib` leaves an up-to-date library alone ("Compiled: 0 files"). It builds it again when a source file, any file these import, the project's name or version, a package it uses or the version of mType has changed.

## Project

| Flag | Description |
|---|---|
| `--init <name> <include>` | Create a new `.mtproj` (e.g. `--init MyApp src/**/*.mt`). |
| `--init-workspace <name>` | Create a new `.mtworkspace`. |
| `--add <pattern> [.mtproj]` | Add an include pattern to the project. |
| `--remove <pattern> [.mtproj]` | Remove an include pattern. |

## Dependencies

| Flag | Description |
|---|---|
| `--deps [project.mtproj]` | Print the dependency tree. |
| `--deps --json [.mtproj]` | Export dependency graph as JSON. |
| `--deps --dot [.mtproj]` | Export dependency graph as Graphviz DOT. |
| `--deps --cycles [.mtproj]` | Detect circular dependencies. |
| `--deps --why <file> [.mtproj]` | Show the import chain to a file. |

## Tests

| Flag | Description |
|---|---|
| `--tests` | Run all test suites (JIT on). |
| `--tests --no-jit` | Run all test suites with JIT disabled (regression pass). |
| `--test <suite>` | Run a specific test suite (JIT on). |
| `--test <suite> --no-jit` | Run a specific suite with JIT disabled. |

## Benchmark

| Flag | Description |
|---|---|
| `--benchmark` | Run the interpreter benchmark suite. |
| `--benchmark=<script.mt>` | Run a single benchmark script. |
| `--benchmark-lexer=<path>` | Run a lexer-only microbenchmark on a `.mt` file. |
| `--benchmark-iterations=<N>` | Measured iterations per script (default 3). |
| `--benchmark-output=<fmt>` | Output format: `text` (default) or `json`. |

## Diagnostics

| Flag | Description |
|---|---|
| `--no-color` | Disable colored output (also `NO_COLOR` env var). |
| `--color=always\|auto\|never` | Force color mode (default: auto / TTY-detect). |
| `--find-script-classes <file>` | List `@Script` classes in a file. |
| `--test-script-objects <file>` | Demo: create objects and call methods from C++. |

## Info

| Flag | Description |
|---|---|
| `--help` | Print this help. |
| `--version`, `-v` | Print the version. |

## Environment

| Variable | Description |
|---|---|
| `MTYPE_LIB` | The standard library folder (it holds `reflect/Class.mt` or `core/reflect/Class.mt`) used by [`getClass()` without an import](../stdlib/reflect.md#getclass-without-an-import) when the program's own imports and project name none. The `lib` folder beside the executable comes last. |
| `MTCPATH` | Folders with compiled libraries (`.mtcLib`), separated by `;` on Windows and by `:` elsewhere. See [Packages](projects.md#packages). |
| `NO_COLOR` | Disable colored output. |

## Examples

```bash
# One-shot
mType hello.mt

# Compile, then run the compiled file
mType --compile hello.mt
mType hello.mtc
# A .mtc / .mtcLib file is tied to the bytecode format of the compiler that
# wrote it; after upgrading mType, recompile (the loader reports the mismatch).

# Multi-file project
mType --init MyApp "src/**/*.mt"
mType --build MyApp.mtproj
mType --build --exe MyApp.mtproj

# Tests + benchmarks
mType --tests
mType --benchmark
```

## See Also

- [Projects](projects.md) — `.mtproj` and `.mtworkspace` configuration.
- [Package Manager](package-manager.md) — `mtpm` CLI.
- [Language Server](language-server.md) — wiring up your editor.
