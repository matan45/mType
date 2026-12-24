---
title: Async / Await
sidebar_position: 9
---

# Async / Await

mType supports asynchronous functions with `Promise<T>` values, scheduled cooperatively on the VM event loop.

## `async` Functions

Mark a function `async` to make it return a `Promise<T>`:

```mtype
function async getMessage(): Promise<Message> {
    Message msg = new Message("Hello from async");
    return msg;
}
```

The return type is wrapped: from inside the function you `return` a `Message`; callers receive a `Promise<Message>`.

Only `async` wraps. A function without it returns the promise itself, and a value is never turned into a promise by an assignment, an argument or a field:

```mtype
function first(): Promise<Message> { return getMessage(); }              // the promise of another function
function second(): Promise<Message> { return new Message("Hello"); }     // compile error: make the function async
Promise<Message> p = new Message("Hello");                               // compile error
```

An `async` function that returns `Promise<void>` ends at its last line or with a bare `return;`. [Lambdas](lambdas.md#results) follow the same rules.

## `await`

Inside another `async` function, use `await` to suspend until a promise resolves:

```mtype
function async testBasic(): Promise<Message> {
    Message result = await getMessage();
    return result;
}
```

### Where the wait happens

An `async` function that awaits a pending promise is taken off the stack, its caller goes on with the promise, and the function continues when the promise settles.

When native code is between the `await` and the event loop, for example a `toString()` that string concatenation calls, or a comparator that a native calls, the frames cannot be taken off. The wait then happens in place: other scheduled work runs, and the function continues where it was once the promise has settled. The value, or the rejection, is the same either way; only the order in which other work runs can differ. If nothing is left to run that could settle the promise, the `await` throws a `RuntimeException`:

```
await would never end: nothing is left to run that could settle the promise
```

## A Complete Example

```mtype
function async getMessage(): Promise<Message> {
    Message msg = new Message("Hello from async");
    return msg;
}

function async testBasic(): Promise<Message> {
    Message result = await getMessage();
    return result;
}

function async main(): Promise<Message> {
    Message msg = await testBasic();
    print("Result: " + msg.getText());
    return msg;
}
```

Top-level `main()` may itself be `async` — the VM runs the event loop until the returned promise settles.

## A Promise Is an Object

A `Promise<T>` converts to `Object` like every other reference: it can be an `Object` argument, an element of a collection, an operand of `isClassOf` and a cast, and it answers `toString()`, `equals()`, `hashCode()` and `getClass()`. Two promises are equal when they are the same promise. It is no other class: casting it to one throws.

```mtype
Object o = getMessage();
print(o isClassOf Promise);              // true
print(o);                                // [Promise:fulfilled] (or pending, rejected)
Promise<Message> p = (Promise<Message>) o;
```

This means a forgotten `await` compiles where an `Object` is expected: `print(getMessage())` and `"" + getMessage()` show `[Promise:fulfilled]` or `[Promise:pending]`, not the message. A parameter, variable or return of the result's own type still reports it: `cannot assign Promise<Message> to Message`.

## Concurrency Patterns

### Sequential

```mtype
A a = await stepA();
B b = await stepB(a);
return b;
```

### Mixing Sync and Async

A regular (non-`async`) function cannot use `await` directly. Wrap synchronous work in an `async` function or call the sync function before/after the await chain.

## See Also

- [Standard Library / Network](../stdlib/net.md) — async HTTP and TCP examples.
- [`mtest` Async Tests](../stdlib/mtest.md) — testing `async` code.
