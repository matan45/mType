---
title: JIT Compiler
sidebar_position: 4
---

# JIT Compiler

The optional JIT (`mType/vm/jit/`) uses [AsmJit](https://asmjit.com) to emit x86-64 native code for hot bytecode methods. JIT is **on by default**; pass `--no-jit` to disable it.

## Status

The JIT scaffolding is in place: tiering, inline caches, on-stack replacement (OSR), and deoptimization. Multiple completed phases have landed as specialized fast paths (e.g. `INVOKE_INT`, `INVOKE_FLOAT`, OSR removal of the deny-list). Some phases remain in progress — see commit history under `mType/vm/jit/`.

## Why Use a JIT

- The interpreter dispatches every instruction; the JIT compiles a sequence of instructions into native code, eliminating dispatch overhead.
- Inline caches specialize call sites for the receiver type, turning megamorphic dispatch into direct branches.
- OSR lets a long-running interpreted loop transfer to JIT-compiled code mid-execution.

## When the JIT Kicks In

A method becomes a JIT candidate after a configurable hotness threshold. The compiled code lives alongside the bytecode; the VM dispatches to it via a small thunk on subsequent calls.

## Inline Caches and Quickening

Common shape-stable call patterns (e.g. method invoked on the same class repeatedly) get specialized:

- **Monomorphic** — single observed type, direct call.
- **Polymorphic** — small set of types, table dispatch.
- **Megamorphic** — fall back to the generic dispatch path.

The bytecode supports cached opcodes (`CALL_METHOD_CACHED`) that the JIT can lower to a direct call when the receiver type is known and stable.

## Deoptimization

When an assumption breaks — for example, a previously-stable receiver type changes — the JIT deopts back to the interpreter at the safest instruction boundary. The bytecode stream and call stack are designed so this transfer is correct without state-loss.

## Inspection

```bash
mType --jit-stats <script.mt>
```

prints JIT compilation counts and the time spent in JITed code after the script finishes.

Two options for debugging the JIT itself change when it compiles:

```bash
mType --jit-threshold=2 --osr-threshold=3 <script.mt>
```

| Option | Default | Meaning |
|---|---|---|
| `--jit-threshold=N` | 100 | Compile a function on its N-th call. |
| `--osr-threshold=N` | 500 | Compile a running loop after N iterations. |

With low values nearly all code runs compiled, so a wrong result of the JIT shows in a short program. They also work with `--run-cached`, `--tests` and `--test <suite>`. Compare with `--no-jit`.

## What Stays in the Interpreter

A function or loop that the JIT does not compile runs in the interpreter, with the same result. `--jit-stats` lists how many were refused and why. Besides instructions without native code, these limits apply:

| Limit | Reason in `--jit-stats` |
|---|---|
| 10,000 instructions in a function or a loop: the time and memory of a compilation grow with the square of the size | `TOO_MANY_INSTRUCTIONS` |
| 1,024 local variables and parameters | `LOCAL_COUNT_EXCEEDED` |
| 32 KB of native stack for one call | `FRAME_TOO_LARGE` |
| A lambda that assigns a variable of the function around it, such as `x -> { sum = sum + x; }`: compiled code would not see the new value | `LAMBDA_ASSIGNS_VARIABLE` |
| The body of a lambda. Only a loop in it is listed | `SHARED_FRAME_REJECTION` |

Functions and loops with `try`, `catch`, `finally` and `throw`, and those that create lambdas which only read their variables, are compiled. A small method that has one of these is called, not inlined.

Async functions are compiled too. An `await` whose promise is settled gives its value in compiled code. At a pending one the call is put aside with its variables, as in the interpreter, and its caller goes on at once. The interpreter runs that call on when the promise is settled; a hot loop in it goes back to compiled code, and the next call of the function runs compiled. `--jit-stats` counts such calls as `Suspended at an await`.

A loop inside a refused function can still be compiled. The code of small methods is copied into their callers (inlined) only until the caller has 10,000 instructions.

## Limitations

The JIT favors code that touches primitives and small monomorphic call sites. Highly polymorphic or boxing-heavy paths can stay in the interpreter. See [Reference / Limitations](../reference/limitations.md) for known JIT corner cases.

## See Also

- [Virtual Machine](vm.md)
- [CLI / Diagnostics](../cli/reference.md#diagnostics)
