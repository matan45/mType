---
title: Classes
sidebar_position: 2
---

# Classes

Classes are mType's core unit of organization.

## Declaration

```mtype
class Person {
    private string name;
    private int age;

    public constructor(string name, int age) {
        this.name = name;
        this.age = age;
    }

    public function greet(): void {
        print($"Hi, I'm {this.name}");
    }
}
```

- Fields go inside the class body, with type annotations.
- The constructor is named `constructor` (no `function` keyword).
- Methods are declared with `function name(args): ReturnType { ... }`.

## Access Modifiers

| Modifier | Visibility |
|---|---|
| `public` | Accessible everywhere |
| `private` | Only inside the declaring class |
| `protected` | Inside the class and subclasses |

A field or method without a modifier is `private`, a constructor `public`. The methods of an interface are always public.

## Inheritance

```mtype
abstract class Shape {
    abstract function getArea(): float;

    public function describe(): void {
        print("I am a shape");
    }
}

class Circle extends Shape {
    private float radius;

    constructor(float r) {
        radius = r;
    }

    public function getArea(): float {
        return 3.14 * radius * radius;
    }
}

Circle c = new Circle(5.0);
print("Area: " + c.getArea());
c.describe();
```

- `extends` introduces a parent class.
- `abstract class` cannot be instantiated; `abstract function` has no body and must be implemented by subclasses.
- `super(...)` in a subclass constructor delegates to the parent constructor:

```mtype
class Derived extends Base {
    public constructor(int v): super(v) { }
}
```

- A constructor without `super(...)` calls the parent's constructor without parameters, as a class without a constructor does. If the parent has only constructors with parameters, that is a compile error. A private constructor does not count here: a class whose constructors are all private cannot be extended.
- `this(...)` as the first statement of a constructor calls another constructor of the class. That one runs the parent's constructor and gives the fields their initial values, after the arguments of `this(...)` are evaluated; `: super(...)` beside it is a compile error. So is `this(...)` anywhere else (after another statement, in a branch, in a lambda, in a method), and constructors that only call each other in a circle.
- `super.name(...)` calls the method the nearest ancestor has, however far up. `toString`, `equals` and `hashCode` are always there: `Object`'s, when no ancestor writes its own.
- A class declares a field name once: a second field `x`, also a static or `final` one beside an instance field, is a compile error.
- A field a subclass declares again under the same name is a second field, not an override. The static type of the receiver picks one, for a read and for a write: `this.n` in the parent's code is the parent's, `super.n` in the child is too, and `base.n = 1` through a `Base` variable leaves the child's `n` alone.
- A field that the receiver's static type does not have is a compile error, like an unknown method: `base.extra` with `extra` declared in a subclass, any field through an interface, `Object` or an unbounded type parameter, `text.length` on a `string`. Cast to the class that has it. Only `.length` may be read from an `Object` or a type parameter, which can hold an array.

Inside an instance method `this.` may be left out, for a member of the class and for an inherited one:

```mtype
import * from "lib/reflect/Class.mt";   // for getClass()

class Counter {
    protected int count = 0;
    public constructor() {}
    public function add(int by): void { count = count + by; }
}

class Steps extends Counter {
    public constructor() : super() {}
    public function walk(): string {
        add(2);                                   // this.add(2)
        return getClass().getName() + ": " + count;
    }
}

print(new Steps().walk());   // Steps: 2
```

The call has the type the method declares, as with `this.`. This includes `toString()`, `hashCode()`, `equals(o)` and `getClass()`, which every class has. A method called this way wins over a free function with the same name and number of parameters. A static method has no `this`: there such a call can only be a static method or a free function. A private method of the parent is not inherited.

## Overriding

A method overrides the inherited method with the same name and the same parameter types. For a generic parent, the types are the ones the `extends` clause gives:

```mtype
class Apple { }
class Gala extends Apple { }
class Basket<T> { }

class Shelf<T> {
    public function store(Basket<T> basket): string { return "shelf"; }
    public function sample(): T? { return null; }
}

class AppleShelf extends Shelf<Apple> {
    public function store(Basket<Apple> basket): string { return "apples"; }
    public function sample(): Gala { return new Gala(); }
}

Shelf<Apple> shelf = new AppleShelf();
print(shelf.store(new Basket<Apple>()));   // apples
```

- **Parameters** must match exactly. A method with the same name and number of parameters but other types (`store(Basket<Pear> basket)`) is a compile error, unless the class also overrides the inherited one: then it is an overload. A `?` inside type arguments (`Basket<Apple?>`) is not compared, unless the parent class has two methods that differ in nothing else: then each has its own override.
- **The return type** may be a subtype, also inside a `Promise`. It may be nullable only if the inherited one is.
- **Access** may not be narrowed, and a `final` method may not be overridden.
- **A static method** may not have the name and parameter types of an inherited instance method, nor an instance method those of an inherited static one: `static function toString(): string` is a compile error. A static method may hide an inherited static one.
- A generic method may rename its type parameters: `<A> m(A x)` overrides `<T> m(T x)`.
- **A private method**, as one without a modifier is, is not overridden. A subclass's method of the same name is another method, calls in the parent still run the private one, and `@Override` on it is a compile error: declare the parent's method `public` or `protected`. An `abstract` method is always inherited.

The rules cover methods of every ancestor. `toString`, `equals` and `hashCode` may be overloaded freely: `equals(Point other)` stands beside `Object`'s `equals`. A call that knows the object or its argument only as an `Object` or a type parameter (a `HashMap` comparing keys) runs the `equals(Object other)` of the class, whether or not it also has an `equals(Point other)`. A class with an `equals(Point other)` alone runs that for a `Point`, and `Object`'s `equals` for anything else.

## Overloading

A class can declare several constructors, or several methods of one name, with different parameter types. The compiler picks one from the static types of the arguments, for `new`, `super(...)`, `this(...)`, `super.m(...)` and method calls alike. For each argument, from best to worst:

| Rank | Argument and parameter | Example |
|---|---|---|
| 1 | the same type | an `Int` for `Int`, also for the `T` of a `Bag<Int>` |
| 2 | `int` to `float` | `5` for `float` |
| 3 | a primitive to its wrapper | `5` for `Int` |
| 4 | a class or interface to its nearest supertype, also the interfaces of a superclass; `Object` comes last | a `Dog` for `Animal` |
| 5 | a wrapper to its primitive | an `Int` for `int` |

```mtype
class Animal { }
class Dog extends Animal { }

class Report {
    public constructor(Animal a) { print("animal"); }
    public constructor(Dog d) { print("dog"); }
}

new Report(new Dog());   // dog, whatever the declaration order

Animal pet = new Dog();
new Report(pet);         // animal: the declared type of `pet` decides
```

The type parameters of the receiver's class count as the types they are bound to, so an `Int` goes to `remove(T)` and an `int` to `remove(int)`:

```mtype
class Bag<T> {
    public function remove(int index): string { return "at an index"; }
    public function remove(T item): string { return "an item"; }
}

Bag<Int> bag = new Bag<Int>();
print(bag.remove(3));            // at an index
print(bag.remove(new Int(3)));   // an item
```

An argument that may be null fits only a parameter that takes null. `f(A a)` and `f(A? a)` have the same parameter types, and so have `f(A[] a)` and `f(A?[] a)`. A class cannot declare both, neither as methods nor as constructors:

```mtype
class Printer {
    public function show(Dog dog): string { return "a dog"; }
    public function show(Animal? animal): string { return "an animal or nothing"; }
}

Dog? found = null;
print(new Printer().show(found));       // an animal or nothing
print(new Printer().show(new Dog()));   // a dog
```

An overload that the caller may not access counts only when no other fits. The method that is called is the one the compiler picked, or one that overrides it: an overload that only a subclass declares is not called through a variable of the parent's type.

A call that fits no constructor, or two equally well, is a compile error. A primitive converts to its own wrapper only, not on to `Object`: `f(5)` does not fit `f(Object o)`, overloaded or not; write `f(new Int(5))`.

Functions choose in the same way. A lambda fits an interface with one method that has as many parameters ([Lambdas](lambdas.md#functional-interfaces)). An overload with type parameters is chosen when none of the others accepts the arguments; a call with explicit type arguments, `f<Int>(x)`, chooses among the overloads with as many type parameters.

The [bounds](generics.md) of the type parameters count too. An overload whose bounds the arguments or the written type arguments break is not considered, wherever it stands:

```mtype
function <T extends Animal> feed(T pet, int portions): string { return "an animal"; }
function <T> feed(T thing, float amount): string { return "anything"; }

print(feed(new Dog(), 2));   // an animal
print(feed("engine", 2));    // anything: a String is no Animal
```

Two declarations of one name must differ in their parameter types. Another return type, other parameter names or another number of type parameters is not enough: `function <A> f(A a)` and `function <A, B> f(A a)` are a duplicate, for functions as for methods.

## Final

- `final class C` — cannot be extended.
- `final function f()` — cannot be overridden.
- `final` on a local or field — write-once. Assigning a final variable again is a compile error, also in a lambda or a function. A final field is assigned by its initializer or by a constructor of the class that declares it, through `this` (`this.count = count;`). Any other store is a compile error: from a method, another object of the class (`other.count = 1`), a subclass constructor, `super.count`, or a lambda written in the constructor.

## Static

```mtype
class Counter {
    public static int total = 0;

    public static function increment(): void {
        Counter::total = Counter::total + 1;
    }
}

Counter::increment();
print(Counter::total);
```

`static` members belong to the class, not instances. **Access them with the scope operator `::`, not `.`** — `ClassName::member` and `ClassName::method(args)`. The `.` operator is for instance access. This applies to every static reference in the language: standard library factories like `Matrix4f::identity()`, reflection lookups like `Class::forName("Service")`, and any user-defined static method.

## Value Classes

`value class` types have **copy semantics** on assignment — assigning one variable to another produces an independent copy, like a struct in other languages.

```mtype
value class Point {
    private int x;
    private int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }

    public function getX(): int { return this.x; }
    public function getY(): int { return this.y; }

    public function toString(): string {
        return "(" + this.x + ", " + this.y + ")";
    }
}

Point p1 = new Point(3, 4);
Point p2 = p1;          // p2 is an independent copy
print(p1.toString());
```

Assigning a field (`p.x = 5`, `p.x++`) and calling a method that assigns one change the variable, not its copies. The value is evaluated before the object changes, so `p.x = (p.y = 5)` changes both fields. So does a call: `p.add(p.y = 5)` runs on the changed value. That holds for a variable of a type parameter bound to a value class (`T extends Point`) too.

A method that changes `this` works on a copy, and the variable gets that copy when the call returns. An `async` method returns at its first wait, so a change after an `await` is a compile error: see [Value Objects](async-await.md#value-objects) for that and for lambdas that run later.

Value classes cannot use `extends` — primitives' Object-subtype membership comes from the type registry, not source-level inheritance.

## Casting

```mtype
class Base { public int value; public constructor(int v) { this.value = v; } }
class Derived extends Base { public constructor(int v): super(v) { } }

Derived d1 = new Derived(10);
Base    b  = (Base) d1;
print(b.value);
```

A cast is checked at run time and throws `ClassCastException` when the object
is not an instance of the target:

- A downcast succeeds only if the object really is of the target class:
  `(Derived) new Base(1)` fails, like `isClassOf`.
- A cast to a generic type compares type arguments, which are invariant:
  a `Box<Tag>` cannot be cast to `Box<Num>`. In generic code a type parameter
  stands for its type argument: `(Pair<Num, T>) o` compares both arguments, and
  `(T[]) o` the element type. One that is not known there (see
  [Type Inference](generics.md#type-inference)) is not compared.
- A cast to a generic type without type arguments compares only the class.
  Use it where any type argument will do: `List<T> that = (List) other;`.
- A cast to a primitive unwraps a matching box held in an `Object`:
  `(int) o` yields the `int` of an `Int`; any other object is an error
  (`Cannot cast Dog to int`), and so is `null` (`Cannot cast null to string`).
  A cast to the box class (`(Int) o`) keeps the box, throws for an object of
  another class (`(String) o` on an `Int` too), and gives `null` for `null`,
  as a cast to any class does. To turn an object into text, call
  `toString()` or use it in an interpolated string.

## Nullable Types

A `?` suffix marks a type nullable:

```mtype
Point? maybe = null;
if (maybe != null) {
    print(maybe.toString());
}
```

Accessing a field or method on a not-proven-non-null receiver is a compile error,
so you normally have to narrow with an `if (x != null)` check first
([Null checks](control-flow.md#null-checks)).

A field that was never assigned holds `null` whatever its declared type. Using
it (a field, a method, a length, an element, a `for`-each source, an `await`)
throws a `NullPointerException` that a `catch` can take. So does reading an
element of a class array that was never set
([Elements that may be null](arrays.md#elements-that-may-be-null)).

### Safe Navigation (`?.`)

The `?.` operator accesses a field or calls a method on a nullable receiver
without the manual null check. If the receiver is `null`, the whole expression
evaluates to `null` instead of throwing:

```mtype
class Address { public String city; constructor(String c) { city = c; } }
class Person  { public Address? address; constructor() { address = null; } }

Person? p = getPersonOrNull();

// Without ?. — verbose narrowing:
Address? a1 = null;
if (p != null) { a1 = p.address; }

// With ?. — equivalent, in one expression:
Address? a2 = p?.address;
```

Key rules:

- **Result is always nullable.** `p?.address` has type `Address?` even though the
  field is declared non-null, because the access may short-circuit to `null`.
- **Whole-chain short-circuit.** In `a?.b?.c`, a `null` at any link makes the
  entire expression `null` without evaluating the rest of the chain:

  ```mtype
  Country? c = person?.address?.country; // null if person OR address is null
  ```

- **Continue a chain with `?.`, not `.`.** Because a safe access yields a nullable
  value, the next link must also use `?.` (or be narrowed first) — `a?.b.c` is
  still a compile error on the nullable `a?.b`.
- **Allowed on non-nullable receivers too.** `?.` is always safe to write, even
  when the receiver can't be `null`.

`?.` works for both field access (`p?.address`) and method calls
(`p?.getAddress()`), including on generic and inherited receivers. It does not
apply to index access (`a?[i]` is not supported).

## See Also

- [Interfaces](interfaces.md)
- [Generics](generics.md)
- [Reflection](../stdlib/reflect.md)
