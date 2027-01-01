---
title: Exceptions
sidebar_position: 5
---

# Exceptions

`lib/exceptions/` defines the exception hierarchy.

## Hierarchy

```text
Exception
├── RuntimeException
│   ├── ClassCastException
│   ├── IllegalArgumentException
│   ├── IllegalStateException
│   ├── IndexOutOfBoundsException
│   ├── NoSuchElementException
│   ├── NullPointerException
│   ├── UnsupportedOperationException
│   └── ReflectiveOperationException
│       ├── ClassNotFoundException
│       ├── NoSuchFieldException
│       ├── NoSuchMethodException
│       ├── IllegalAccessException
│       ├── InstantiationException
│       └── InvocationTargetException
└── (your custom exception classes)
```

All exceptions extend `Exception` and carry a message accessible via `getMessage()`. An exception can carry the one that caused it: `getCause()` returns it, or null; build one with the `(string msg, Exception? cause)` constructor of `Exception`, `RuntimeException` or `ReflectiveOperationException` (MYT-552).

Reflection raises the `ReflectiveOperationException` family (and `IllegalArgumentException` for a bad argument), so a missing member or an access violation can be caught like any other exception. What a reflectively invoked method or constructor throws arrives as an `InvocationTargetException` whose `getCause()` is the original. See [Reflection → Errors](reflect.md#errors).

## Throwing

```mtype
import * from "lib/exceptions/IllegalArgumentException.mt";

if (input == "") {
    throw new IllegalArgumentException("input cannot be empty");
}
```

## Catching

```mtype
import * from "lib/exceptions/Exception.mt";

try {
    risky();
} catch (Exception e) {
    print("error: " + e.getMessage());
}
```

A single `try` can have multiple `catch` clauses for different exception types; the first compatible one runs.

## Errors of the Run Time

What goes wrong while a correct program runs is an exception too, so a `catch` can take it and `finally` blocks run:

| Exception | Raised by |
| --- | --- |
| `NullPointerException` | a field, a method, an element, the `length` or the value of `null`; a for-each over `null`; an `iterator()` that returns `null`; `throw` of a `null` that the compiler could not know, such as a field that was never assigned |
| `IndexOutOfBoundsException` | an index outside the array; a start outside the text in `substring` |
| `ClassCastException` | a cast to a type the object does not have; `o[0]` or `o.length` when the `Object` or `T` holds no array; a for-each over an element of an `Object[]` or `T[]` that is neither an array nor an `Iterable`; an object with other type arguments than the elements of its array (`Box<String>` into a `Box<Int>[]`) |
| `IllegalArgumentException` | a negative array size; `Random.nextInt(min, max)` when `max` is not greater than `min` |
| `UnsupportedOperationException` | replacing a row of an array that was created with all its sizes |
| `IllegalStateException` | a call into a plugin or library that was unloaded; a [`blockOn`](../language/async-await.md#blockon) that would never end, or that the host program does not allow to wait |

```mtype
import * from "lib/exceptions/ClassCastException.mt";
import * from "lib/primitives/Int.mt";

Object o = new Int(5);
try {
    print(o[0]);
} catch (ClassCastException e) {
    print(e.getMessage());    // Cannot access an element of Int: it is not an array
}
```

The class must be part of the program: import it, or a file that imports it. Without it the exception is a `RuntimeException` or an `Exception`, whichever the program has. A program with none of them ends at the error.

These errors end the program, and neither `catch` nor `finally` runs:

- a division or a modulo by zero, and a shift by less than 0 or more than 63
- a stack overflow, and an array that does not fit in memory
- a call that waits with `await` when nothing is left to run that could settle the promise ([When a Program Ends](../language/async-await.md#when-a-program-ends))

An `async` function ends at the first two kinds of error as well, and none of its own `catch` and `finally` blocks run. Its promise is rejected with a `RuntimeException`, though, so the code that waits for it with `await` or `blockOn` can catch that.

## Custom Exceptions

```mtype
import * from "lib/exceptions/Exception.mt";

class ValidationException extends Exception {
    public constructor(string message): super(message) { }
}
```

Declare what a method throws using `@Throw`:

```mtype
@Throw(exceptions = [ValidationException])
public function validate(string input): bool { ... }
```

## Uncaught Exceptions

An exception nothing catches ends the program. The error names its class, its message, the place of the `throw` and the calls that led there, the last one first; each line has the place its function was called from:

```text
error[MT-E5003]: uncaught exception of type 'RuntimeException': count is negative: -1
  --> orders.mt:6:13
   |
 6 |             throw new RuntimeException("count is negative: " + count);
   |             ^ thrown here
   = stack trace:
         at Orders::price/int$static (orders.mt:13:56)
         at total/int,int (orders.mt:16:19)
         at __script_main__ (orders.mt)
```

When the exception was made with a cause, the report goes on with a line for each exception that led to it, the nearest first. Each has the place where it was thrown, if it was:

```text
         caused by IllegalStateException: disk full (thrown at store.mt:7:43)
```

An error that no `catch` can take (a division by zero, a stack overflow) is reported the same way, and so is an error in a compiled program (`--compile`, `--build --exe`), which names the source files it was built from. `getStackTrace()` gives a caught exception's calls as text.

An exception that `await` or `blockOn` passes on is reported where it was thrown. The last line of its trace has the place of the wait:

```text
         awaited at orders.mt:21:5
```

An exception that leaves an `async` function whose promise nobody awaits ends the program too. Its trace ends with

```text
         nothing awaited the promise this rejected
```

See [Unhandled Rejections](../language/async-await.md#unhandled-rejections).

The trace is the same whether the JIT compiled the code or not; [Reference / Limitations](../reference/limitations.md) has the two exceptions.

## Network Exceptions

`lib/net/exceptions/` provides network-specific subclasses:

- `NetworkException`
- `ConnectionException`
- `DnsException`
- `HttpException`
- `TimeoutException`

See [Network](net.md) for how they're raised.

## See Also

- [Language / Control Flow](../language/control-flow.md#try--catch--finally)
- [Annotations](../language/annotations.md) — `@Throw`
