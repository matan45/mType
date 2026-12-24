---
title: Primitives
sidebar_position: 1
---

# Primitives

mType has four built-in primitive types and a generic single-slot container.

| Lowercase (raw) | Wrapper class | Notes |
|---|---|---|
| `int` | `Int` | 64-bit signed integer |
| `float` | `Float` | 64-bit IEEE float |
| `bool` | `Bool` | `true` / `false` |
| `string` | `String` | UTF-8 string, interned in the string pool |
| — | `Box<T>` | Generic single-slot container |

The lowercase forms (`int`, `float`, `bool`, `string`) are the raw primitives. The capitalized wrappers (`Int`, `Float`, `Bool`, `String`) are object types that flow through generic containers and `Object`-typed APIs.

## Literals

```mtype
int    n      = 42;
float  pi     = 3.14;
bool   ok     = true;
string greet  = "Hello";
```

Hex literals are written `0x...`. Floats accept exponent notation: `1.5e3`.

## Default values and null

A primitive never holds `null`. A variable, field or array element without a value starts as `0`, `0.0`, `false` or `""`:

```mtype
int    count;
string text;
count = count + 1;     // 1
text += "a";           // "a"
```

Assigning `null` to a primitive, `string` included, is a compile error, also through a conditional (`ok ? 1 : null`) or as an argument or a return value. Use the wrapper class for a value that may be absent:

```mtype
import * from "lib/primitives/String.mt";

String? nickname = null;
if (nickname != null) {
    string shown = nickname;   // unboxed
    print(shown);
}
```

## Wrappers

```mtype
import * from "lib/primitives/Int.mt";

Int boxed = new Int(42);
print(boxed.getValue());      // 42
print(boxed.compareTo(new Int(10)));  // 1 (greater)
```

`Int`, `Float`, and `Bool` provide `getValue()`, comparison, and arithmetic methods. `Bool` adds `and`, `or`, `xor`, `not`. `Float` adds `lessThan`, `greaterThan`, and `toInt`.

A box can be `null` when its type says so (`Int?`). `==` and `!=` take null like any other value: null equals only null, whichever side it is on.

```mtype
import * from "lib/primitives/Int.mt";

Int? count = null;
print(count == 2);      // false
print(count != 2);      // true
print(count == null);   // true
```

The arithmetic operators and `<`, `<=`, `>`, `>=` need a value: `count + 1` or `count < 2` on an `Int?` is a compile error until a null check comes first (`if (count != null) { ... }`).

## `Box<T>`

A generic single-slot holder for any class type. A type argument is a class, so a primitive goes in as its wrapper (`Box<string>` is a compile error):

```mtype
import * from "lib/primitives/Box.mt";
import * from "lib/primitives/String.mt";

Box<String> name = new Box<String>(new String("World"));
name.setValue(new String("mType"));
print(name.getValue());  // mType
```

Useful when a closure or a generic API needs a value that can be replaced.

## Conversion

| From → To | How |
|---|---|
| `int` ↔ `float` | Implicit widening on `int → float`; explicit `(int) f` for the reverse. |
| `int` → `Int` | Implicit where an `Int` is wanted: a variable, field, array element, argument or result. Or `new Int(n)`. |
| `Int` → `int` | Implicit where an `int` is wanted. Or `boxed.getValue()`. |
| anything → `string` | string interpolation `$"{value}"` or `+` concatenation: `+` gives a `string` when one side is a `string` or an object that is no number (a `String`, a `Bool`, an object of your own class), whatever the other side is. `bool + bool` is a compile error, also with `Bool` objects. A value that may be `null` needs a null check first, except beside a `string` (`"n = " + n`). |

The parts of an interpolated string are joined as text, whatever their type: `$"{1}{2}"` is `12`, and a part that is `null` reads `null`. An expression in the braces keeps its own rules (`$"{1 + 2}"` is `3`) and may contain another interpolated string: `$"{n > 1 ? $"{n} items" : "one item"}"`.

A cast of `null` to a wrapper gives `null`, as for any class: `(Int) null`. A cast of `null` to a primitive is an error. A method that neither a primitive nor its wrapper has (`count.nope()`) is a compile error.

## Increment and decrement

`++` and `--` change an `int` or `float` variable, field or array element by one. An `Int` or a `Float` gets a new object; an `Int?` must be checked for `null` first. The postfix form yields the value before the change, the prefix form the value after it:

```mtype
int a = 0;
int b = a++;    // b == 0, a == 1
int c = ++a;    // c == 2, a == 2

int[] xs = [10, 20, 30];
int i = 0;
int first = xs[i++];   // first == 10, i == 1
xs[i]++;               // xs[1] == 21
```

The operand is evaluated once (`xs[j++]++` increments one element and `j` once). Anything else, such as a call result (`f()++`), is a compile error.

## Compound assignment

`target += value` stores `target + value` in the target; `-=`, `*=`, `/=` and `%=` work the same way. The target is evaluated once, before the value:

```mtype
int[] xs = [10, 20, 30];
int i = 0;
xs[i++] += 5;                // xs[0] == 15, i == 1
nextAccount().total += 1;    // one call
int now = (xs[i] *= 2);      // now == 40, xs[1] == 40
```

An assignment is an expression. Its value is what was stored, with the type of the target.

See [Standard Library / Primitives](../stdlib/primitives.md) for full method lists.
