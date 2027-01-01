---
title: Virtual Machine
sidebar_position: 3
---

# Virtual Machine

The VM (`mType/vm/runtime/`) is a stack-based execution engine.

## Key Components

- **Specialized instruction executors** — each instruction category has a dedicated executor (Single Responsibility Principle).
- **Call stack** — managed with overflow detection.
- **Async support** — cooperative scheduling on a built-in event loop.
- **Debugger hooks** — instrumented for breakpoints and stepping when run via `--debug`.

## Configuration

The VM exposes two tunable parameters:

| Parameter | Default | Notes |
|---|---|---|
| `DEFAULT_CALL_STACK_CAPACITY` | 64 frames | Initial reservation. |
| `DEFAULT_MAX_CALL_STACK_SIZE` | 1000 frames | Hard cap; aborts with a stack-trace error. |

```cpp
// Construct with a custom max depth
VirtualMachine vm(environment, /*maxStackDepth=*/2000);
```

## Stack Overflow

Hitting the depth limit aborts with a helpful error showing the call stack — usually a sign of unbounded recursion.

## Instruction Set

Every instruction is dispatched through an executor. Dispatch is **not** a `switch` over a function pointer table — executors aren't virtual, so the JIT can specialize directly for the common case (see [JIT](jit.md)).

## Class Metadata at Runtime

Bytecode files carry enough class metadata to support reflection and dynamic class lookup (`Class::forName`). The VM maintains a registry of loaded classes, methods, fields, and annotations; reflection APIs read directly from this registry.

## Async Scheduling

A call of an `async` function runs like any other call until it awaits a pending promise. Then its one frame, with its operands and the place of the `await`, moves from the stacks into a continuation, and the caller goes on with the promise of the call. The continuation waits at the awaited promise. The top level of a script waits the same way.

Settling a promise runs nothing at once. It puts a job for each continuation that waits on the event loop, in the order in which they began to wait. The job puts the frame back on the stacks and goes on after the `await`, with the value or by throwing the rejection.

The loop (`mType/runtime/EventLoop`) belongs to the thread of the VM. It has:

- **Jobs**, first in, first out. All of them run, also those they add, before anything else does.
- **Timers**, the earliest first.
- **An inbox**, in which worker threads, such as those of the network, hand over their results.

It sleeps while there is nothing to run, and ends when none of these are left and nothing outside can add one. A call that still waits then is an error.

`blockOn` is the only wait that stays on the native stack. It runs the loop inside the call until its promise is settled, so waits inside each other end in the reverse order of their start.

A whole program runs its loop to the end after its own code. A host that embeds the VM runs the loop itself: see [Native Interop](../cli/native-interop.md#async-calls).

## See Also

- [Pipeline](pipeline.md)
- [JIT](jit.md)
- [Reflection](../stdlib/reflect.md)
- [Async / Await](../language/async-await.md)
