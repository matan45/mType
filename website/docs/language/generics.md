---
title: Generics
sidebar_position: 4
---

# Generics

Generic classes, interfaces, and methods let you write code that works over many types without duplication.

## Generic Class

```mtype
class Box<T> {
    T value;

    public function setValue(T newValue): void {
        value = newValue;
    }

    public function getValue(): T {
        return value;
    }
}
```

Instantiate with an explicit type argument:

```mtype
Box<Int> intBox = new Box<Int>();
intBox.setValue(new Int(42));
Int result = intBox.getValue();
```

Multiple type parameters use comma-separated syntax: `class Pair<A, B> { ... }`.

A generic class or interface in an `extends` or `implements` clause needs its type arguments:

```mtype
class IntBox extends Box<Int> { }      // or: class Named<T> extends Box<T> { }
class AnyBox extends Box { }           // error: Class 'Box' expects 1 type argument(s) but 0 provided
```

## Generic Interface

```mtype
interface Iterable<T> {
    function iterator(): Iterator<T>;
}

interface Iterator<T> {
    function hasNext(): bool;
    function next(): T;
}
```

## Generic Method

A method can introduce its own type parameter, independent of the class:

```mtype
class Utils {
    public static function <T> first(ArrayList<T> list): T {
        return list.get(0);
    }
}
```

A call names the type arguments after the method: `Utils::first<Int>(list)`, `box.id<Int>(x)`, `this.id<Int>(x)`, and `super.id<Int>(x)` for the parent's method.

A static member cannot use the type parameters of its class, since there is no object whose type arguments they would stand for. A static method declares its own:

```mtype
class Box<T> {
    public static T? last;                              // error: Static field 'last' cannot use the type parameter 'T' of its class 'Box'
    public static function <V> of(V value): Box<V> {    // right
        return new Box<V>(value);
    }
}
```

## Bounded Generics

Constrain a type parameter with `extends`:

```mtype
import * from "lib/interfaces/Comparable.mt";

class SortedList<T extends Comparable<T>> {
    // T is guaranteed to provide a compareTo(T) method
}
```

A value of type `T` has the methods its bound declares or inherits, and those of
`Object` (`toString()`, `equals()`, `hashCode()`, `getClass()`). Any other call is
a compile error, also when every type argument in the program has the method:

```mtype
function <T> talk(T one): string {
    return one.speak(); // error: Method 'speak' not found on type parameter 'T' (bound: Object)
}

function <T extends Animal> talk(T one): string {
    return one.speak(); // fine
}
```

Operators follow the bound as well: a `T extends Int` counts as an `Int`, while a plain `T` may or may not be a number. Generic code that adds or compares sizes needs such a bound, a cast, or a function that does it:

```mtype
function <T> next(T one): int { return one + 1; }            // error: cannot apply '+' to T and int
function <T extends Int> next(T one): int { return one + 1; } // fine
function <T> show(T one): string { return "" + one; }         // fine: the result is a text
```

Several bounds are written by repeating the type parameter, one bound after the other. It stays one type parameter, so a use takes one type argument, which must satisfy every bound:

```mtype
class Label<T extends Named, T extends Sized> {
    private T one;
    public constructor(T one) { this.one = one; }
    public function text(): string { return this.one.name() + this.one.size(); }
}

Label<Box> label = new Label<Box>(box); // Box implements Named, Sized
```

When several bounds have a method of the same name, a call chooses among all of them, as among the overloads of one class: with `T extends Reader, T extends Writer` and a `copy(File to)` in one and a `copy(Text to)` in the other, the argument decides.

A repeated name without a further bound (`<T, T>`), or one that does not directly follow (`<T extends Named, U, T extends Sized>`), is a compile error.

To call a method that only some type arguments have, test and cast first:
`if (one isClassOf Animal) { Animal a = (Animal) one; ... }`.

Every type written in a program is checked against the number and the bounds of the type parameters of the class or interface it instantiates: `extends` and `implements` clauses, `new`, casts, and member, parameter, return and variable types.

```mtype
class Pear { }
SortedList<Pear>? list = null;
// compile error: Type argument 'Pear' of 'SortedList<Pear>' does not satisfy 'T extends Comparable<T>'
```

An argument satisfies a bound when it is the bound itself or a subtype with the same type arguments. A type parameter satisfies it through its own bounds: `class Titles<U extends Named> extends Box<U>` needs the `extends Named`. `?` is ignored. A bound that names no known type is a compile error.

The type arguments of a call are checked as well, written or [inferred](#type-inference):

```mtype
function <T extends Comparable<T>> larger(T a, T b): T { return a.compareTo(b) > 0 ? a : b; }

larger<Pear>(one, two);
larger(one, two);
// compile error: Type argument 'Pear' of function 'larger' does not satisfy 'T extends Comparable<T>'
```

When an argument inherits its `Comparable`, T is the class that declares it: for `class Person implements Comparable<Person>` and `class Employee extends Person`, `larger(employee, employee)` is a `larger<Person>`. `larger<Employee>` is an error.

## Nullable Type Arguments

A type argument may be nullable. Inside `Holder<Apple?>`, `T` is `Apple?`: null is accepted where a `T` goes in, and a `T` that comes out needs a null check:

```mtype
Holder<Apple?> h = new Holder<Apple?>(null);
h.set(new Apple());
print(h.get().grams);        // compile error: nullable receiver
Apple? a = h.get();
if (a != null) { print(a.grams); }
```

The same holds for the type arguments of a call: `id<Apple?>(null)` is an `Apple?`.

With `Holder<Apple>`, `h.set(null)` is a compile error. A for-each over an `Iterable<Apple?>` still accepts a loop variable declared `Apple`: declare it `Apple?` to have it checked.

The `?` is a compile-time check only: `Holder<Apple?>` and `Holder<Apple>` are the same class at run time, and one can be assigned to the other.

## Type Inference

A call of a generic function or method, also of a method of an interface, may leave out its type arguments. The arguments say what they are:

```mtype
function <T> boxOf(T value): Box<T> { return new Box<T>(value); }
function <T> first(List<T> list): T { return list.get(0); }
function <T> later(T a, T b): T { return b; }

boxOf(new Int(1));              // boxOf<Int>
first(names);                   // a List<String>: T is String, exactly
later(new Dog(), new Cat());    // T is Animal, the nearest type that both are
later(new Dog(), new Int(1));   // error: Type parameter 'T' cannot be both 'Dog' and 'Int'
```

A literal takes the type that the parameter needs: `lead([1, 2])` for a `<T> lead(T[] items)` is a `lead<Int>` and passes an `Int[]`. There is no `int?`, so `orElse(null, 4)` for a `<T> orElse(T? a, T b)` is an `orElse<Int>`.

An argument that may be null makes T a type that may be null, and a result of that type needs a null check:

```mtype
Dog? found = null;
Dog? again = later(new Dog(), found);   // later<Dog?>
Dog sure = later(new Dog(), found);     // error: Cannot assign nullable value to non-nullable type 'Dog'
```

A type parameter that no argument names is taken from what the call is used for: the variable, field or element it is assigned to, the declared result it is returned as, or the parameter it is passed to. An `await` passes it on: `Box<Int> box = await emptyLater();` asks for a `Promise<Box<Int>>`. A call that is only a part of the value, such as an argument, an index or an operand, is not asked for the type of the whole.

```mtype
function <T> empty(): Box<T> { return new Box<T>(null); }

Box<Int> box = empty();         // empty<Int>
box = empty();
function make(): Box<String> { return empty(); }
empty();                        // error: Cannot infer type parameter(s) 'T' for function 'empty'
```

Where the arguments say another type than the target, the type of the target is taken if every argument fits it:

```mtype
function <T> twoOf(T a, T b): Two<T> { return new Two<T>(a, b); }

Box<Animal> box = boxOf(new Dog());                    // boxOf<Animal>: a Dog is an Animal
Two<Object> two = twoOf(new Dog(), new Rock());        // twoOf<Object>
Box<Animal> wrong = boxOf(new Rock());                 // error: 'T' inferred as 'Rock' from arguments but expected type suggests 'Animal'

Box<Dog> dogs = boxOf(new Dog());
Box<Box<Animal>> nested = boxOf(dogs);                 // error: a Box<Dog> is no Box<Animal>
```

The last line is an error because type arguments are [invariant](#type-parameters-are-types), and so are arrays: a `Dog[]` does not fit an `Animal[]`.

- When a class or an interface has several methods of the name, the arguments choose the method first, and its type arguments are found after that. Written type arguments choose among the methods with that many type parameters.
- What a lambda returns is not looked at. A type parameter that nothing else names must be written (`apply<Int, String>(x -> "" + x)`). Only a method called on an interface may leave it out: the `R` of `stream.map(x -> x * 2)` stays unknown, and so does the type of the result, unless the call or the target says it (`stream.map<Int>(x -> x * 2)`). A result of an unknown type is checked when the program runs, where a primitive is needed: `int first = stream.map(x -> x).findFirst();` takes an `int` or an `Int`, and anything else is a `ClassCastException`.
- Instantiation needs type arguments, written out or as a [diamond](#diamonds). A bare `new ArrayList()` is not accepted.

### Diamonds

`new Box<>(...)` finds its type arguments as the call of a generic function does, from its arguments and from the place it is used in. The object is the one that the written type arguments make.

```mtype
Box<Int> empty = new Box<>(null);          // new Box<Int>(null), of a constructor Box(T? value)
List<Int> list = new ArrayList<>();        // new ArrayList<Int>()
Box<Animal> wide = new Box<>(new Dog());   // new Box<Animal>(new Dog())
Object box = new Box<>(new Dog());         // new Box<Dog>(...)
box isClassOf Box<Dog>;                    // true

Box<Dog> wrong = new Box<>(new Rock());    // error: 'T' inferred as 'Rock' from arguments but expected type suggests 'Dog'
Box<Dog> none = new Box<>(null);           // error where new Box<Dog>(null) is one: for a constructor Box(T value)
```

- When the class has several constructors, each of them finds its own type arguments, and the one that fits best with them runs: `Box<Dog> b = new Box<>(dog, 2);` runs what `new Box<Dog>(dog, 2)` runs.
- Arguments of different classes make T the nearest type that they share, which may be `Object`: `new Two<>(new Dog(), new Cat())` for a constructor `Two(T a, T b)` is a `Two<Animal>`. Where one of them may be null, T takes null: `new Two<>(new Dog(), null)` is a `Two<Dog?>`, and `new Two<>(new Box<>(new Dog()), new Box<>(null))` a `Two<Box<Dog?>>`.
- A number, text or boolean makes its class the type argument: `new Box<>(5)` is a `Box<Int>` where `Int` is imported.
- Where neither an argument nor the target says what `T` is (`Object o = new ArrayList<>();`), it stays unknown: the object is an `ArrayList`, but no `ArrayList<Int>`. Write the type argument if the program asks for it later.

## Type Parameters Are Types

Inside generic code, a type parameter is a type of its own. It can stand for any type that its bound allows, so nothing else is assignable to it, and nothing that holds one type fits where a `T` is asked for:

```mtype
function <T> wrap(T value): Box<T> {
    return new Box<Int>(new Int(1));
    // error: cannot assign Box<Int> to Box<T> (T is a type parameter of 'wrap' and may be any type)
}
function <T, U> second(T a, U b): T {
    return b;                   // error: cannot assign U to T
}
```

Use `T` where you mean it (`new Box<T>(value)`), or a concrete type in the declaration (`Box<Int>`). When the program knows more than the compiler, cast: `(T) value`, `(Box<T>) box`. The cast is checked at run time against what `T` stands for in that call.

Inside `class Node<T>`, `this` is a `Node<T>`.

Type arguments are invariant: a `Box<Dog>` is no `Box<Animal>`, also in an array, and a `T[]` is no `Object[]`.

## See Also

- [Standard Library / Collections](../stdlib/collections.md) — `ArrayList<T>`, `HashMap<K, V>`, `Stream<T>`.
- [Pattern Matching](pattern-matching.md) — typed dispatch with generics.
