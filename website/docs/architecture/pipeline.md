---
title: Compilation Pipeline
sidebar_position: 2
---

# Compilation Pipeline

```text
Source Code (.mt)
    ↓
Lexer (Tokenization)
    ↓
Parser (AST Construction)
    ↓
AST Optimizer (optional, by optimization level)
    ├─ Lombok Synthesis Pass
    ├─ Structural Equality Synthesis Pass
    ├─ Constant Folding Pass
    ├─ Dead Code Elimination Pass
    └─ Escape Analysis Pass
    ↓
Bytecode Compiler
    ↓
Bytecode Program (.mtc)
    ↓
Virtual Machine (stack-based execution)
    ↓
Result
```

## Stages

### 1. Lexer

Translates source text to a token stream. Tracks source locations for diagnostics; balances brackets so the parser can recover from mismatched delimiters.

### 2. Parser

Constructs the AST from tokens. Specialized sub-parsers handle classes, interfaces, expressions, statements, lambdas, and types. Errors are accumulated rather than aborting on the first failure.

### 3. AST Optimizer

Optional, pluggable passes:

- **Lombok Synthesis** — generates the members `@Getter`, `@Setter`, `@ToString`, `@Data`, `@Builder` and the constructor annotations ask for.
- **Structural Equality Synthesis** — generates `equals` / `hashCode` for structural classes, and default ones for a subclass that would otherwise inherit a pair ignoring its fields.
- **Constant Folding** — reduces `1 + 2` to `3` at compile time. The bytecode compiler does the same for the literals of a text in every body: `"a" + 1 + x` is the text `"a1"` and `x`.
- **Dead Code Elimination** — removes unreachable branches. Preserves `@Script` and `@Throw` annotations.
- **Escape Analysis** — allocates objects that never escape their function on the frame instead of the heap.

Optimization level selects which passes run. Debug compiles skip optimization to keep source-line mapping faithful.

### 4. Bytecode Compiler

Lowers AST to a stack-based instruction stream. Emits:

- Instructions and their operands.
- A constant pool (strings, numbers).
- Class metadata (fields, method tables, generic parameters).
- Source locations for debugger and stack-trace use.

Output is either an in-memory `BytecodeProgram` (for `mType script.mt`) or a serialized `.mtc` file (for `mType --compile`). A `.mtc`, a `.mtcLib` and the program in a built `.exe` carry a checksum, and the indices, jump targets and tables the VM relies on are checked once when the file is loaded: a file that was cut off or changed ends in one error, "The compiled file is damaged or incomplete".

### 5. Virtual Machine

Executes the bytecode. See [VM](vm.md).

## Execution Modes

1. **Direct** — `mType script.mt`. Compiles AST → bytecode in memory and executes.
2. **Compile** — `mType --compile script.mt`. Emits `script.mtc`.
3. **Cached** — `mType script.mtc` (or `mType --run-cached script.mtc`). Loads bytecode and executes. The file lists the libraries it was compiled with, and [the run loads them](../cli/projects.md#running-with-packages).
4. **Project Build** — `mType --build [project.mtproj]`. Compiles every source file and writes a `.mtc` for each that a run can start with, or bundles them into a `.mtcLib` or native `.exe`.

## See Also

- [VM](vm.md)
- [JIT](jit.md)
