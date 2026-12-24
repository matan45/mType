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
│   ├── IllegalArgumentException
│   ├── IndexOutOfBoundsException
│   ├── NullPointerException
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

A run-time error of the VM (a division by zero, a stack overflow) is reported the same way, and so is an error in a compiled program (`--compile`, `--build --exe`), which names the source files it was built from. `getStackTrace()` gives a caught exception's calls as text.

An exception that `await` passes on is reported where it was thrown. The last line of its trace has the place of the `await`:

```text
         awaited at orders.mt:21:5
```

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
