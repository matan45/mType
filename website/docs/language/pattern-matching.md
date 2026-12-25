---
title: Pattern Matching
sidebar_position: 10
---

# Pattern Matching

`match` performs typed dispatch on a value, with each `case Type binding -> { ... }` arm matching when the runtime type is compatible.

## Basic Form

```mtype
match (s) {
    case Circle c -> {
        print("Circle r=" + c.getRadius() + " area=" + s.area());
    }
    case Rectangle r -> {
        print("Rect " + r.getWidth() + "x" + r.getHeight());
    }
    case Triangle t -> {
        print("Triangle area=" + s.area());
    }
    default -> {
        print("Unknown shape");
    }
}
```

- The case `Circle c` introduces a new local `c` of type `Circle`, bound to `s` if the runtime type matches.
- The pattern names any type that `isClassOf` takes, also with type arguments or as an array: `case Box<Int> b`, `case int[] r`. In generic code `case T v` tests for the type argument. A type that no import brings in is a compile error.
- A type pattern never matches `null`, so `case Int? n` is an error: use `case null`.
- Arms are checked top-to-bottom; the first compatible match runs.
- A `default ->` arm catches anything not matched above.

## Value and null patterns

An arm can also name a value or `null`. Values compare as the labels of a [`switch`](control-flow.md#switch--case--default) do: a box matches the primitive that it holds, and a value that could never match is a compile error, as are two literals with one value, a second `case null` and a second `default`.

```mtype
match (count) {              // Int? count
    case null  -> print("nothing");
    case 0     -> print("zero");
    case limit -> print("at the limit");   // a variable
    case Int n -> print("some: " + n);
}
```

## When to Use `match` vs `switch`

| Need | Use |
|---|---|
| Branch on a primitive value (int, string) | [`switch`](control-flow.md#switch--case--default) |
| Branch on the runtime type of an object | `match` |

## Sealed-Class-Style Hierarchies

Combine `match` with abstract base classes to express closed sets of variants:

```mtype
abstract class Shape {
    abstract function area(): float;
}

class Circle    extends Shape { /* ... */ }
class Rectangle extends Shape { /* ... */ }
class Triangle  extends Shape { /* ... */ }

function describe(Shape s): void {
    match (s) {
        case Circle c    -> print("circle");
        case Rectangle r -> print("rect");
        case Triangle t  -> print("tri");
        default          -> print("other");
    }
}
```

## See Also

- [Classes](classes.md) — abstract classes and inheritance.
- [Control Flow](control-flow.md#switch--case--default) — value-based `switch`.
