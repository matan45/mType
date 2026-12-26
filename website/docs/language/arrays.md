---
title: Arrays
sidebar_position: 11
---

# Arrays

Arrays are fixed-length, indexed sequences of a single element type. They're a built-in language feature, separate from the dynamic `ArrayList<T>` in the standard library — when you need a growable sequence, reach for `ArrayList<T>` instead.

## Declaration

Two ways to create an array:

```mtype
// 1. Allocate a fixed-size array; primitive elements start as 0, 0.0, false or "".
int[]    nums   = new int[10];
string[] names  = new string[3];

// 2. Initialize from a literal.
int[]    primes = [2, 3, 5, 7, 11];
string[] words  = ["hello", "world"];
```

The element type sits before the `[]`. Any type works as an element: primitives, classes, interfaces, generics, lambdas (via SAM-interface types).

Every element of a literal is checked against the declared element type, at any depth: `int[][] g = [[1, 2], [3.5]]` is a compile error (`expected 'int' but got 'float' at index [1][0]`).

## Indexing

Zero-based, with bounds checking:

```mtype
int[] a = [10, 20, 30];
print(a[0]);            // 10
a[2] = 99;
print(a[2]);            // 99
```

Out-of-range access throws `IndexOutOfBoundsException`.

An index is an `int`, or an `Int`, which is unboxed. The same holds for the size in `new int[n]`, where a negative one throws an `IllegalArgumentException`. Any other type is a compile error (`Array index must be an int, got string`), and so is an `Int?` that is not checked for `null`.

Only an array has elements. Indexing anything else is a compile error (`Cannot index a value of type 'ArrayList<Int>': only arrays have elements. Use get(...) and set(...)`), a `string` included. An `Object` or a type parameter can hold an array, so there the check happens when the program runs: without an array, `o[0]` and `o.length` throw a `ClassCastException`.

## `length`

Every array exposes a `length` property:

```mtype
int[] a = [1, 2, 3, 4, 5];
for (int i = 0; i < a.length; i++) {
    print(a[i]);
}
```

An array is an `Object`, so it also has `toString()` (`"int[5]"`), `equals(other)` and `hashCode()` (both by identity) and `getClass()`.

## Iteration

```mtype
int[] a = [1, 2, 3, 4, 5];

// Indexed
for (int i = 0; i < a.length; i++) {
    print(a[i]);
}

// Enhanced for (for-each)
for (int x : a) {
    print(x);
}
```

The for-each form works on any array regardless of element type.

## Multi-Dimensional Arrays

Multi-dim arrays are arrays-of-arrays:

```mtype
int[][] matrix = [[1, 2, 3],
                  [4, 5, 6],
                  [7, 8, 9]];

for (int i = 0; i < matrix.length; i++) {
    for (int j = 0; j < matrix[i].length; j++) {
        print(matrix[i][j]);
    }
}
```

You can also allocate them shape-first:

```mtype
int[][] grid = new int[3][];
for (int i = 0; i < grid.length; i++) {
    grid[i] = new int[3];
}
```

:::note
An array of `int`, `float`, `bool` or `string` that is created with all its sizes (`new int[3][3]`) is one block, and its rows are views of it. Assigning a whole row (`grid[i] = newRow`) throws an `UnsupportedOperationException`: set the elements one by one, or create the array as `new int[3][]`, whose rows can be replaced.
:::

In any other array of arrays a row can be replaced, also by a literal, which is built as the row's type:

```mtype
Int[][] rows = new Int[2][2];
rows[1] = [1, 2];       // an Int[]
```

## Arrays of Class / Interface Types

Class- and interface-typed arrays are first-class:

```mtype
interface Drawable {
    function draw(): string;
}

Drawable[] shapes = new Drawable[3];
shapes[0] = new Circle(5);
shapes[1] = new Rectangle(10, 20);
shapes[2] = new Circle(3);

for (int i = 0; i < shapes.length; i++) {
    print(shapes[i].draw());
}
```

A subclass instance can be stored in a base-class slot — `Animal[] a = new Animal[3]; a[0] = new Dog(...);` works because each element assignment is an ordinary upcast.

## Elements that may be null

The elements of a `Shape[]` are shapes, never `null`: `null`, or a value that may be `null`, does not go into one (compile error). For an array with gaps, put a `?` after the element type:

```mtype
import * from "lib/primitives/Int.mt";

Int?[] scores = new Int?[3];      // three times null
scores[0] = 7;
scores[1] = null;

for (Int? score : scores) {
    print(score == null ? "none" : "scored");   // scored, none, none
}

Int? first = scores[0];           // check a copy: elements are not narrowed
if (first != null) {
    print(first + 1);             // 8
}
```

A `?` after the brackets is about the array itself: `Int[]?` is an array of `Int`, or `null`; `Int?[]?` may be `null` and hold `null`. `new Int[]?[2]` makes an array for two such rows. An array that may be `null` needs a check before it is indexed, measured (`.length`) or walked with a `for`-each. A primitive is never `null`, so `int?[]` is a compile error. An `Int[]` can be used where an `Int?[]` is expected, not the other way round.

A new `Shape[]` starts without elements. To read one that was never set throws a `NullPointerException` at the read:

```mtype
Shape[] shapes = new Shape[2];
shapes[0] = new Circle(3);
print(shapes[0].area());
print(shapes[1].area());   // NullPointerException: Element 1 of the 'Shape[]' was never set. ...
```

Where `null` is allowed, the read gives `null` instead: `shapes[1] == null`, `shapes[1]?.area()`, `Shape? s = shapes[1];`, a parameter or a result declared `Shape?`, `print(shapes[1])` and text (`"" + shapes[1]`). The `?` of an element is for the compiler only: `getClass()`, `isClassOf`, casts and overloads see a `Shape[]` in both.

## Array Reference Invariance

While *element* assignment respects subtyping, *whole-array* references are **invariant**:

```mtype
Dog[] dogs = new Dog[2];
Animal[] animals = dogs;      // ✗ rejected — array references are invariant
```

This is intentional — it prevents writes through an `Animal[]` alias from depositing a non-`Dog` into the underlying `Dog[]`. To pass elements into a base-typed slot, copy them individually:

```mtype
Animal[] animals = new Animal[dogs.length];
for (int i = 0; i < dogs.length; i++) {
    animals[i] = dogs[i];      // ✓ element-wise upcast
}
```

An array literal takes the type of the place it is written in, so `Animal[] pets = [new Dog("Rex"), new Cat("Tom")];` works. Where the place is a parameter of an overloaded method, the elements choose the most specific overload that takes all of them; `[]` fits every one, so it needs a typed variable. An array *variable* chooses only the overload with its own element type:

```mtype
function feed(Dog[] dogs): void { ... }
function feed(Animal[] animals): void { ... }

feed([new Dog("Rex")]);                    // feed(Dog[])
feed([new Dog("Rex"), new Cat("Tom")]);    // feed(Animal[])
```

## Arrays as Parameters and Return Values

Arrays can be passed and returned like any other reference type:

```mtype
function sum(int[] xs): int {
    int total = 0;
    for (int x : xs) { total = total + x; }
    return total;
}

function range(int n): int[] {
    int[] out = new int[n];
    for (int i = 0; i < n; i++) { out[i] = i; }
    return out;
}
```

Mutations made by the callee are visible to the caller — array values are passed by reference, not copied.

## When to Use What

| Need | Use |
|---|---|
| Fixed-size, low-overhead, primitive-heavy | Built-in array (`int[]`, `float[]`) |
| Growable, with `add` / `remove` / `forEach` | [`ArrayList<T>`](../stdlib/collections.md) |
| Streaming / functional pipelines | [`Stream` API](../stdlib/stream.md) on top of either |

## See Also

- [Standard Library / Collections](../stdlib/collections.md) — `ArrayList<T>`, `HashMap<K,V>`, etc.
- [Generics](generics.md)
- [Control Flow](control-flow.md) — for/for-each loops
