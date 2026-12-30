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

A condition is a `bool`, or a `Bool`, which is unboxed (a `T extends Bool` in generic code as well). The same holds for loops, `?:`, `!`, `&&` and `||`. A number, a string, an object, a promise or `null` is a compile error, and so is a `Bool?` that is not checked for `null`: write the question out.

```mtype
if (count != 0) { ... }          // not: if (count)
if (node.next != null) { ... }   // not: if (node.next)
if (await isReady()) { ... }     // not: if (isReady())
if (flag == true) { ... }        // Bool? flag: false and null both go on
```

### Null checks

After a check, a variable or a field that may be `null` is used like one that may not. The compiler follows every way that leads to a line: a check counts where it was made on all of them, and an assignment of a value that cannot be `null` counts like a check. The parts of a statement are checked in the order in which they run: in `add(node.v, count(node = null), node.v)` only the last `node` may be `null`.

```mtype
function area(Shape? shape): float {
    if (shape == null) {
        shape = new Circle(1.0);
    }
    return shape.area();       // set on both ways
}

function depth(Node start): int {
    int steps = 0;
    Node? node = start.next;
    while (node != null) {
        steps++;
        node = node.next;      // node may be null again after this line
    }
    return steps;
}
```

A check inside a branch does not count after it, unless the other branch leaves with `return`, `throw`, `break` or `continue`. Only variables and fields are followed, not calls or array elements: copy `map.get(key)` or `items[i]` to a variable and check that.

The compiler does not look into the methods that you call, and it does not know every reference to an object. A field that was checked or set counts as set until the code after it assigns the field itself:

```mtype
function first(): int {
    if (this.head == null) {
        return -1;
    }
    this.clear();              // sets this.head to null
    return this.head.v;        // compiles, and throws a NullPointerException
}
```

Copy the field to a local variable when a call in between may change it.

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

The source must not be `null`: one that may be needs a check before the loop (compile error).

An element of an `Object[]` or a `T[]` can be a source too. The loop then finds out when it starts what the element is: an array and an `Iterable` are iterated, anything else is a `ClassCastException`.

When the loop reaches its end, and when a `break` or a `return` leaves it, it calls `close()` of the iterator. The value of a `return` is computed first. A `finally` block inside the loop runs before `close()`, one around the loop after it. An exception that `iterator()`, `hasNext()`, `next()` or `close()` throws can be caught around the loop.

An exception that leaves the loop, from its body or from `hasNext()` or `next()`, closes the iterator too, before a `catch` or `finally` around the loop runs. If `close()` throws as well, the first exception goes on and the one of `close()` is dropped.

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

A label may be any expression of a type that `==` accepts beside the value. A label that could never match, such as a string on an `Int` or a number on an `Object`, is a compile error. So are two literal labels with one value (`case 2:` and `case 2.0:`) and a second `default:`. The value of a variable or a constant used as a label is not looked at: of two labels that are equal at run time, the first one matches.

The cases share one scope: a variable declared in one of them is known in those below it, and not after the `switch`. A case that is entered directly has not run the declaration above it, so it must assign the variable before it reads it:

```mtype
function size(int n): int {
    switch (n) {
        case 1:
            int width = 10;
            return width;
        case 2:
            width = 20;      // without this line: "Variable 'width' of type 'int' is read before it is assigned"
            return width;
    }
    return 0;
}

print(size(2));   // 20
```

A case in braces (`case 1: { ... }`) keeps its variables to itself, as every block does, and so does an arm of a `match`.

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

A `finally` block always executes, however the `try` or a `catch` is left: at its end, by an exception, or by a `return`, `break` or `continue`. Only an error that [ends the program](../stdlib/exceptions.md#errors-of-the-run-time), such as a division by zero, passes it. The value of a `return` is computed first, then `finally` runs, then the function returns that value; assigning to a variable in `finally` does not change it.

A `finally` that is itself left by `return`, `break`, `continue` or an exception overrides what was under way: the earlier return is dropped, and so is an exception that no `catch` took.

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

Only `Exception` and classes that inherit from it can be thrown. Another type, `null`, and a value that may be `null` are compile errors.

Methods that throw checked exceptions should declare them with `@Throw`:

```mtype
@Throw(exceptions = [ValidationException])
public function validate(string input): bool { ... }
```

## Returning a value

Every path through a function, method or block lambda with a return type must end in a `return` or a `throw`; a missing one is a compile error. An endless loop without a `break` (`while (true)`, `for (;;)`), a `match` whose arms all return, and a `switch` with a `default` count as such an end. In a `switch`, a `case` that does not return runs into the next one, so the last one must return, and no `break` may leave the `switch`.

```mtype
function sign(int n): int {
    if (n < 0) {
        return -1;
    }
    return n == 0 ? 0 : 1;   // without this line: a compile error
}
```

## Code that never runs

Statements behind a `return`, `throw`, `break` or `continue`, and the branch or loop that the literal `true` or `false` rules out, are checked like all other code: a type error in them is a compile error. They are left out of the compiled program.

## See Also

- [Pattern Matching](pattern-matching.md)
- [Annotations](annotations.md) — `@Throw`
- [Standard Library / Exceptions](../stdlib/exceptions.md)
