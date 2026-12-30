---
title: Interfaces
sidebar_position: 3
---

# Interfaces

Interfaces declare a contract that classes can implement. They contain only method signatures; methods in interfaces have no body.

## Declaration

```mtype
interface Drawable {
    function draw(): void;
    function getArea(): float;
}
```

## Implementation

```mtype
class Circle implements Drawable {
    private float radius;

    public constructor(float r) {
        this.radius = r;
    }

    public function draw(): void {
        print($"Drawing circle r={this.radius}");
    }

    public function getArea(): float {
        return 3.14 * this.radius * this.radius;
    }
}
```

The method that implements an interface's is `public` and not `static`; the class may inherit it.

A class can implement multiple interfaces:

```mtype
class Square implements Drawable, Comparable<Square> {
    // ...
}
```

## Polymorphism

```mtype
Drawable d = new Circle(5.0);
d.draw();
print(d.getArea());
```

The static type of `d` is `Drawable`; the runtime dispatches to `Circle.draw` and `Circle.getArea`.

Arguments of a call through an interface are checked against the interface's signature, like a class method's: a parameter typed by the interface's type parameter takes the receiver's type argument (`accept(T v)` on a `Consumer<Num>` takes a `Num`), and a primitive is not an `Object`.

## Object's Methods

Every value behind an interface is an `Object`, so `toString()`, `equals(other)`, `hashCode()` and `getClass()` can be called on it although the interface does not declare them:

```mtype
print(d.toString());
if (d.equals(other)) { ... }
```

An interface may still declare one of them itself; its own declaration is then the one that counts.

## Overloads by Parameter Count

An interface may declare several methods with one name when their parameter
counts differ. A class must implement each of them, and a call through the
interface picks the one with the matching number of arguments (a lambda
argument takes its type from that method):

```mtype
interface Counter {
    function bump(): int;
    function bump(int by): int;
}
```
<sub>From `interface/pass/interfaceArityOverload.mt`.</sub>

Two methods with the same name and the same parameter count in one interface
are a compile error ("declares method 'put' twice with 1 parameters"):
overloads that differ only by parameter type are not supported. The rule holds
for the methods of the interfaces it extends too. A class may implement two
interfaces that declare one name with different parameter types, and a call
through either runs the method with its parameter types. A class implements one
interface with one list of type arguments: `implements Sink<Int>, Sink<String>`
is a compile error, also when a parent brings one of them. An interface
with two methods, inherited ones included, is not a functional interface, so a
lambda cannot be assigned to it. `toString()`, `hashCode()` and `equals(Object)`
do not count next to another method, because every value has them already.

## Extending an Interface

An interface may extend others and declare an inherited method again. The method keeps its types, with the type arguments the `extends` clause gives, since one class method answers for both:

```mtype
class Apple { }

interface Source<T> {
    function get(): T?;
    function put(T item): void;
}

interface AppleSource extends Source<Apple> {
    function get(): Apple;             // never null: allowed
    function put(Apple? item): void;   // also takes null: allowed
}
```

Another parameter or return type is a compile error, and so is a parameter that no longer takes null or a result that newly may be null.

## Generic Interfaces

Interfaces can take type parameters:

```mtype
interface Comparator<T> {
    function compare(T a, T b): int;
}

class IntComparator implements Comparator<Int> {
    public function compare(Int a, Int b): int {
        return a.compareTo(b);
    }
}
```

The standard library ships several functional / SAM interfaces — see [Stream API](../stdlib/stream.md) and [Functional Interfaces](../stdlib/overview.md).

## Default Implementations

Interfaces in mType are pure contracts — they cannot provide method bodies. Use an abstract class if you need to share implementation across implementers.

## See Also

- [Classes](classes.md) for the `extends` form
- [Lambdas](lambdas.md) — lambdas implement single-abstract-method interfaces
