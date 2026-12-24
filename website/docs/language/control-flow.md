---
title: Control Flow
sidebar_position: 6
---

# Control Flow

mType supports the usual structured control statements plus pattern matching (covered separately).

## `if` / `else`

```mtype
if (x > 0) {
    print("positive");
} else if (x < 0) {
    print("negative");
} else {
    print("zero");
}
```

## Conditional expression

`condition ? a : b` evaluates one of its two branches. Where the value is used for something with a type (a declaration, an assignment, an argument, a return value, a field, an array element, the result of a lambda), each branch must have that type:

```mtype
Shape shape = isRound ? new Circle() : new Square();
IntOp op = isDouble ? x -> x * 2 : x -> x + 1;
Cat pet = isRound ? new Cat() : new Dog();   // error: cannot assign Dog to Cat
```

The expression itself has one type, whichever branch runs:

| Branches | Type |
|---|---|
| the same type | that type |
| a primitive and its own wrapper (`1` and an `Int`) | the primitive; the wrapper is unboxed |
| the same, and one of them may be null | the wrapper, which may be null |
| two kinds of numbers (`1` and `2.5`, `1` and a `Float`) | `float` |
| `null` and a class type | that class type, which may be null |
| `null` and a primitive | the wrapper, which may be null |
| two class types | the one that accepts the other, else their nearest common superclass, else the only interface both implement, else `Object` |
| a primitive and anything else (`1` and `"a"`) | none: a compile error |

## Loops

### `for`

```mtype
for (int i = 0; i < 5; i++) {
    print(i);
}
```

### `while`

```mtype
int n = 0;
while (n < 5) {
    n = n + 1;
}
```

### `do` / `while`

```mtype
int dk = 0;
do {
    dk = dk + 1;
} while (dk < 2);
```

### Enhanced `for` (for-each)

Iterate any `Iterable<T>`:

```mtype
for (String word : list) {
    print(word);
}
```

## `break` and `continue`

```mtype
for (int i = 0; i < 10; i++) {
    if (i == 5) { break; }
    if (i % 2 == 0) { continue; }
    print(i);
}
```

## `switch` / `case` / `default`

```mtype
int x = 2;
switch (x) {
    case 1:
        print(100);
        break;
    case 2:
        print(200);
        break;
    case 3:
        print(300);
        break;
    default:
        print(999);
        break;
}
```

`break` is required to prevent fall-through. For typed dispatch, use [Pattern Matching](pattern-matching.md).

The value is evaluated once and compared with the labels in order, as `==` does it: a box matches the primitive that it holds, an `int` matches the same `float`. A value that is `null` matches only `case null`, else `default`.

```mtype
import { Int } from "lib/primitives/Int.mt";

function name(Int? n): string {
    switch (n) {
        case 1: return "one";
        case 2: return "two";
        case null: return "nothing";
        default: return "many";
    }
}

print(name(new Int(2)));   // two
print(name(null));         // nothing
```

A label may be any expression of a type that `==` accepts beside the value. A label that could never match, such as a string on an `Int` or a number on an `Object`, is a compile error.

## `try` / `catch` / `finally`

```mtype
import * from "lib/exceptions/Exception.mt";

function test(): int {
    try {
        throw new Exception("Test exception");
    } catch (Exception e) {
        print("In catch: " + e.getMessage());
        return 30;
    } finally {
        print("In finally");
        return 40;  // overrides the catch return
    }
}
```

A `finally` block always executes; its `return` overrides earlier returns from `try` or `catch`.

Custom errors subclass `Exception` (or one of `RuntimeException`, `IllegalArgumentException`, `IndexOutOfBoundsException`, `NullPointerException`, `ClassNotFoundException`).

```mtype
class ValidationException extends Exception {
    public constructor(string message): super(message) { }
}
```

## `throw`

```mtype
if (input == null) {
    throw new IllegalArgumentException("input cannot be null");
}
```

Methods that throw checked exceptions should declare them with `@Throw`:

```mtype
@Throw(exceptions = [ValidationException])
public function validate(string input): bool { ... }
```

## Returning a value

Every path through a function, method or block lambda with a return type must end in a `return` or a `throw`; a missing one is a compile error. An endless loop without a `break` (`while (true)`, `for (;;)`) and a `match` whose arms all return count as such an end.

```mtype
function sign(int n): int {
    if (n < 0) {
        return -1;
    }
    return n == 0 ? 0 : 1;   // without this line: a compile error
}
```

## See Also

- [Pattern Matching](pattern-matching.md)
- [Annotations](annotations.md) — `@Throw`
- [Standard Library / Exceptions](../stdlib/exceptions.md)
