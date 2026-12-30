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

Two boxes of different classes are never equal: `new Int(2) == new Float(2.0)` is `false`, although `2 == 2.0` is `true`. Compare the values: `a.getValue() == b.getValue()`.

The arithmetic operators and `<`, `<=`, `>`, `>=` need a value: `count + 1` or `count < 2` on an `Int?` is a compile error until a null check comes first (`if (count != null) { ... }`).

## Operators

What an operator takes follows from the types of its operands. Anything else is a compile error. A box counts as the value it holds, and a `T extends Int` as an `Int`.

| Operator | Operands | Result |
|---|---|---|
| `+` | two numbers (`int`, `float`, `Int`, `Float`) | the sum: an integer when both are, otherwise a floating-point number |
| `+` | a text (`string`, `String`) and anything | the two joined as a text |
| `+` | an object that is never a number, such as one of your own class, and a number, a `bool` or another object | the two joined as a text |
| `-` `*` `/` `%` | two numbers | as for the sum |
| `+x` `-x` | a number | a number of the same kind |
| `<` `<=` `>` `>=` | two numbers | `bool` |
| `==` `!=` | two numbers, two bools, two texts, or two objects of which one can be an instance of the other's type; `null` and anything | `bool` |
| `&` `\|` `^` `<<` `>>` `~x` | integers (`int`, `Int`) | `int` |
| `&&` `\|\|` `!x` | bools (`bool`, `Bool`) | `bool` |

`true < false`, `"a" < "b"`, `true + 1` and `new Int(1) == new String("1")` are errors, for instance. For the order of two strings see `compareTo` of `String`.

An `Object`, a type parameter without a bound, or an interface that `Int` implements (`Comparable<Int>`) may or may not hold a number. Cast it before you count with it or compare its size. Beside a text, or an object that is never a number, no cast is needed, since the result is a text whatever it holds:

```mtype
import * from "lib/primitives/Int.mt";

Object o = new Int(2);
int next = (Int) o + 1;       // 3; `o + 1` is a compile error
string shown = "" + o + 1;    // "21"
```

`/` on two integers cuts off the fraction (`7 / 2` is `3`, `-7 / 2` is `-3`). `%` is the remainder and has the sign of the left operand: `-7 % 3` is `-1`, `7.5 % 2` is `1.5`. Dividing by zero ends the program with "Division by zero" or "Modulo by zero", also with floating-point numbers; no `catch` can take it, so check the divisor first.

An operand that may be `null` needs a null check first. The exceptions are `==` and `!=`, and `+` beside a `string`, where a null reads `null`: `"n = " + n`. A `String?` as the left operand of a string literal, or beside another `String`, still needs the check: with `String? s`, `"a" + s` works and `s + "b"` is a compile error.

The compiler does not know every type, for example that of a lambda parameter passed to some generic methods. An operator on such a value is checked by the same rules when it runs.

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
| anything → `string` | string interpolation `$"{value}"` or `+` beside a `string`, as in `"" + value`. See [Operators](#operators). |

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
