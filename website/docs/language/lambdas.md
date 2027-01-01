---
title: Lambdas
sidebar_position: 5
---

# Lambdas

Lambdas are anonymous functions that implement single-abstract-method (SAM) interfaces.

## Basic Syntax

```mtype
interface Function {
    function apply(int x): int;
}

Function doubler = x -> x * 2;
print("5 doubled is: " + doubler.apply(5));
```

The arrow form is `(args) -> expression` for a single expression, or `(args) -> { ... return value; }` for a block.

The expression may be an assignment, also a compound one. Its value is the lambda's result; an interface whose method returns `void` drops it:

```mtype
interface Change {
    function apply(int by): void;
}

int total = 10;
Change add = by -> total += by;
add.apply(5);
print(total);  // 15
```

It may be another lambda too: `a -> b -> a + b`. A lambda can also be a branch of `?:`: `Op op = up ? a -> a + 1 : a -> a - 1;`.

## Capturing Variables

Lambdas capture variables from the enclosing scope by reference. Modifications made to captured variables outside the lambda are visible inside:

```mtype
int[] data = [1, 2, 3, 4];
ArrayOperation sumCalc = () -> {
    int total = 0;
    for (int i = 0; i < data.length; i++) {
        total = total + data[i];
    }
    return total;
};
int sum = sumCalc.execute();
```

Because a lambda runs later, a null check made outside it only holds inside it
when the captured variable cannot change in between. If the variable is
assigned after the lambda is created, in a loop around the lambda, or in
another lambda or function, check it inside the lambda instead:

```mtype
Box? b = find();
if (b != null) {
    Reader r = () -> b.value;   // compile error: `b` is assigned below
    b = null;
}

Reader safe = () -> { if (b != null) { return b.value; } return -1; };
```

All lambdas created in a loop share the variables declared in the loop body:
each iteration writes the same variable, so they all see its last value.

## Multi-arg Lambdas

```mtype
interface BiFunction {
    function apply(int a, int b): int;
}

BiFunction add = (a, b) -> a + b;
print(add.apply(2, 3));  // 5
```

## Lambdas with the Stream API

```mtype
import * from "lib/primitives/Int.mt";
import * from "lib/collections/ArrayList.mt";

ArrayList<Int> numbers = new ArrayList<Int>();
numbers.add(new Int(1));
numbers.add(new Int(2));
numbers.add(new Int(3));

Int sum = numbers.stream()
    .filter(x -> x > 2)
    .map(x -> x * 10)
    .reduce(0, (a, b) -> a + b);

print(sum);
```

## Results

The result of a lambda is checked and converted like the return value of the method it implements: a `String` is unboxed for a `string`, an `int` is boxed for an `Int` and widened for a `float`, and `null` is no result where a primitive is returned. A type parameter counts as the type it is bound to, so `Fn<Int, String> f = a -> a;` is a compile error. For a `void` method the value of the expression is dropped, and a block uses a bare `return;`.

For a method that returns a `Promise`, either return a promise or make the lambda `async`:

```mtype
interface Loader { function load(int id): Promise<Message>; }

Loader direct = id -> getMessage();                  // the promise getMessage() returns
Loader waits = async id -> await getMessage();       // async: the value is wrapped
Loader wrong = id -> new Message("Hello");           // compile error: expected Promise<Message> but got Message
```

An `async` lambda gives a promise, so it does not fit a method that returns, say, an `Int`. It fits a `void` method, where nobody waits for it, and one that returns `Object`. An exception that leaves a lambda nobody waits for is an [unhandled rejection](async-await.md#unhandled-rejections) and ends the program, so catch it in the lambda. `await` in a lambda that is not `async` is a compile error, also inside an `async` function.

## Object's Methods

`toString()`, `equals(other)` and `hashCode()` on a lambda answer for the lambda itself and never run its body: `toString()` gives `"<object>"`, and two lambdas are equal only when they are the same object. The exception is an interface whose single method is itself one of these, such as `interface Shown { function toString(): string; }`: calling it through that interface runs the lambda.

An interface that declares some of these next to one other method is still a functional interface, and the lambda implements that other method:

```mtype
interface Op {
    function run(int a): int;
    function equals(Object other): bool;
}

Op twice = a -> a * 2;
print(twice.run(4));          // 8
print(twice.equals(twice));   // true, the lambda did not run
```

A lambda made in a generic function keeps that call's type arguments: `function <A> only(): Predicate<Object> { return o -> o isClassOf A; }` tests for `Text` when called as `only<Text>()`, wherever the lambda runs.

## Functional Interfaces

Wherever a lambda stands (a declaration, an assignment, an argument, a field, an array element, a `return`), the type it is given to must be an interface with exactly one method, and the lambda must have as many parameters as that method. `Object` takes any lambda. Everything else is a compile error:

```mtype
function use(BiFunction f): void { }

use(a -> a);                 // compile error: the method has two parameters
Box box = a -> a;            // compile error: Box is a class
```

Own and inherited methods count together. A method that is declared again counts once:

```mtype
interface Reader<T> { function read(string line): T; }
interface IntReader extends Reader<Int> { }

IntReader reader = line -> new Int(1);
```

With several overloads the number of parameters chooses. When two interfaces fit, the call is ambiguous; a cast names the one you mean:

```mtype
interface Reader { function read(): string; }
interface Printer { function show(int page): void; }
interface Counter { function add(int n): void; }

function use(Reader r): void { }
function use(Printer p): void { }
function use(Counter c): void { }

use(() -> "text");             // Reader
use((Printer) (n -> print(n))); // without the cast: ambiguous with Counter
```

The parentheses around the lambda may be left out: `(Printer) n -> print(n)`. `async` goes between them, `(Loader) async n -> new Int(n)`, for an interface `Loader` whose method returns a `Promise<Int>`.

A lambda keeps the interface it was made for, with its type arguments. An `Object` that holds one can be tested and cast, also when `T` was a type parameter where the lambda was made:

```mtype
Printer printer = n -> print(n);
Object object = printer;
print(object isClassOf Printer);    // true, also for an interface Printer extends
print(object isClassOf Counter);    // false, although the methods look alike
Printer same = (Printer) object;    // the same lambda: same == printer
Counter other = (Counter) object;   // ClassCastException: Cannot cast a lambda for Printer to Counter
```

A lambda that is made where only an `Object` is asked for implements no interface, so every such cast of it fails. Name the interface there: `Object object = (Printer) (n -> print(n));`. `getClass()` gives the one `lambda` class for all of them.

The standard library provides ready-made SAM interfaces:

- `Function<T, R>` — `apply(T): R`
- `BiFunction<A, B, R>` — `apply(A, B): R`
- `Consumer<T>` — `accept(T): void`
- `Predicate<T>` — `test(T): bool`
- `Comparator<T>` — `compare(T, T): int`
- `BinaryOperator<T>` — `apply(T, T): T`

## See Also

- [Interfaces](interfaces.md) — what lambdas conform to.
- [Standard Library / Stream](../stdlib/stream.md) — chained operations using lambdas.
