---
title: Annotations
sidebar_position: 8
---

# Annotations

Annotations attach metadata to declarations. mType ships several built-in annotations and lets you define your own.

## Built-in Annotations

| Annotation | Purpose |
|---|---|
| `@Override` | Declares the method overrides a parent method (compile-time check). |
| `@Throw(exceptions = [...])` | Declares the checked exceptions a method may throw. |
| `@Script` | Marks a class for embedding from C++ (FFN / native interop). |
| `@EntryPoint` | Marks the class whose static `main(string[] args)` a [native executable](../cli/projects.md#the-main-of-an-executable) runs. |
| `@Retention(...)` | Sets the lifetime of a user-defined annotation: `SOURCE` (stripped at compile time) or `RUNTIME` (kept for reflection). Without it, an annotation is kept. |
| `@Inherited` | On an annotation declaration: a class annotation of that type is also seen on subclasses through reflection. |
| `@Target([...])` | Restricts where a user-defined annotation can be applied: `CLASS`, `METHOD`, `FIELD`, `PARAMETER`, etc. |
| `@Getter` / `@Setter` | Generate `getX()` / `setX(value)` accessors for every field. |
| `@ToString` | Generate a structural `toString()`. |
| `@NoArgsConstructor` / `@AllArgsConstructor` | Generate a zero-arg / all-fields constructor. |
| `@EqualsAndHashCode` | Request structural `equals()` / `hashCode()`. |
| `@Data` | Bundle of `@Getter` + `@Setter` + `@ToString` + `@EqualsAndHashCode` + a required-args constructor. |
| `@Builder` | Generate a fluent companion builder and a static `builder()` factory. |
| `@Proxyable` | On an interface (experimental): generate its proxy class, for [`Proxy::newProxyInstance`](../stdlib/reflect.md#interface-proxies-experimental). |
| `@Test`, `@BeforeAll`, `@AfterAll`, `@BeforeEach`, `@AfterEach` | Lifecycle annotations from the [`mtest`](../stdlib/mtest.md) framework. |

## `@Throw`

Declares the checked exceptions a method may throw.

```mtype
class ValidationException extends Exception {
    public constructor(string message): super(message) { }
}

class UserService {
    @Throw(exceptions = [ValidationException])
    public function validateUser(string username): bool {
        if (username == "") {
            throw new ValidationException("empty");
        }
        return true;
    }
}
```

The `exceptions` array must be supplied — even for a single exception class.

## `@Script`

Tags a class for native interop. The C++ host can locate, instantiate, and call methods on `@Script` classes via the embedded API.

```mtype
@Script
public class GameLogic {
    public constructor() { }

    public function onStart(): void { print("started"); }
    public function onUpdate(float deltaTime): void { /* ... */ }
    public function onDestroy(): void { }
}
```

A concrete `@Script` class must declare a no-arg constructor and the **required** `onStart()` /
`onUpdate(float)` / `onDestroy()`. It may also declare the **optional** `onLateUpdate(float)`,
`onFixedUpdate(float)`, `onEnable()`, `onDisable()` hooks — the host calls them only if present. See
[Native Interop → Lifecycle hooks](../cli/native-interop.md#lifecycle-hooks) for when each fires.

The required hooks may be **inherited**: the validator resolves them through the whole
inheritance chain, so a base class (e.g. an engine-provided `Behaviour`) can supply default
implementations and the `@Script` subclass overrides only what it needs with `@Override`.
The no-arg constructor stays an own-class requirement — constructors don't inherit (a class
that declares no constructor gets an implicit no-arg one, which counts).

```mtype
public class Behaviour {
    public constructor() { }
    public function onStart(): void { }
    public function onUpdate(float deltaTime): void { }
    public function onDestroy(): void { }
}

@Script
public class Turret extends Behaviour {
    public constructor() : super() { }

    @Override
    public function onUpdate(float deltaTime): void { /* the only hook it needs */ }
}
```

Use `mType --find-script-classes <file.mt>` to list `@Script` classes in a script.

See [Native Interop (FFN)](../cli/native-interop.md) for the full embedding API and the C++ side of the bridge.

## `@Override`

```mtype
class Parent {
    public function greet(): void { print("hi"); }
}

class Child extends Parent {
    @Override
    public function greet(): void { print("hey"); }
}
```

If the method does **not** override anything, the compiler raises an error.

On an interface method, `@Override` says the method redeclares one of an interface it extends (directly or not): one with the same name and parameter count must exist there.

```mtype
interface Shape {
    function area(): int;
}

interface Square extends Shape {
    @Override
    function area(): int;
}
```

## Boilerplate Synthesis (Lombok-style)

These compile-time markers tell the compiler to generate common boilerplate —
accessors, constructors, `toString`, `equals`/`hashCode`, and builders — directly
into the class before bytecode generation. The generated members behave exactly
like hand-written ones: they participate in dispatch and overriding, and
reflection lists them as ordinary members. Only the structural
`equals`/`hashCode` are marked synthetic, so `getDeclaredMethods()` leaves them
out; `getDeclaredMethod("equals", 1)` still finds them.

Synthesis covers every file of the program, not just the one being run: a class
declared in an imported file gets its members, and so does every file of a
project or `.mtcLib` build. A class may extend a class from another file; its
builder and all-args constructor include the inherited fields.

Generation always **skips a member you already declared** — write your own
`getName()` or constructor and the matching synthesis is suppressed for it.
`value` classes are skipped entirely. On an abstract class every annotation but
`@Builder` works, and its subclasses inherit the members. A generated
constructor or builder setter takes null only for a field declared nullable
(`Apple? note`).

### `@Getter` / `@Setter`

```mtype
@Getter
@Setter
class Person {
    private string name;
    private int age;
}

Person p = new Person();   // default constructor
p.setName("Bob");
p.setAge(30);
print(p.getName());        // Bob
```

`@Setter` skips `final` fields.

`@Getter` and `@Setter` may also be placed on an **individual field** instead of
the class, generating an accessor for just that field:

```mtype
class Box {
    @Getter private int width;   // getWidth() generated
    private int secret;          // no accessor
}
```

### `@NoArgsConstructor` / `@AllArgsConstructor`

```mtype
@AllArgsConstructor
class Animal {
    protected string name;
}

@AllArgsConstructor
class Dog extends Animal {
    private string breed;
}

Dog d = new Dog("Rex", "Lab");   // inherited `name` forwarded via super(...)
```

`@AllArgsConstructor` walks the parent chain: inherited fields come first in the
parameter list and are forwarded to `super(...)`, then the class's own fields are
assigned.

### `@ToString`

```mtype
@ToString
@AllArgsConstructor
class Point {
    private int x;
    private int y;
}

print(new Point(3, 4).toString());   // Point(x=3, y=4)
```

Object-typed fields are rendered through their own `toString()`; a `null`
object field renders as the literal `null`. Inherited fields are folded in too,
except `private` parent fields (unreadable from a subclass).

### `@Data`

`@Data` is shorthand for `@Getter` + `@Setter` + `@ToString` +
`@EqualsAndHashCode` plus a constructor over the `final` fields:

```mtype
@Data
class Pair {
    private final int a;
    private final int b;
}

Pair p1 = new Pair(1, 2);
Pair p2 = new Pair(1, 2);
print(p1.equals(p2));   // true — structural equality
print(p1.toString());   // Pair(a=1, b=2)
```

That constructor calls no constructor of a parent class. In a class whose parent
has only constructors with parameters it is left out when the class has another
one, written or from `@AllArgsConstructor` or `@Builder`; without another one it
is a compile error.

`equals`/`hashCode` are produced by the structural-equality optimizer pass, so
two instances with equal fields compare equal and hash alike (suitable for
`HashMap`/`HashSet` keys). Both must be of the same class: an object never equals
one of a subclass, in either direction. Opting in with `@Data` / `@EqualsAndHashCode` covers
primitive (`int`/`float`/`bool`/`string`) and object/class-typed fields —
object fields compare via their own `equals`/`hashCode`. Parameterized-generic
fields (e.g. `List<T>`, arrays) are not covered: such a class keeps `Object`'s
default `equals`/`hashCode`.

The default compares two objects of the same class field by field, inherited
(also `private`) and redeclared fields included, and hashes the same fields. A
subclass of a class with generated methods never inherits a pair that would
ignore its own fields: it gets its own, or the default. `super.equals(other)`,
`super.hashCode()` and `super.toString()` reach the nearest ancestor that
declares them, or the default.

### `@Builder`

```mtype
@Builder
@Getter
class Config {
    private int port;
    private string host;
}

Config c = Config::builder()
    .port(8080)
    .host("localhost")
    .build();
```

`@Builder` emits a companion `ConfigBuilder` class with one fluent setter per
field plus `build()`, and a static `Config::builder()` factory. It also ensures
an all-args constructor exists for `build()` to call. On an abstract class it is
a compile error: put it on the concrete subclasses, whose builders include the
inherited fields.

The builder of a generic class takes its type arguments at `builder`:

```mtype
@Builder
class Entry<K, V> { public K key; public V value; }

Entry<Apple, Int> e = Entry::builder<Apple, Int>().key(new Apple()).value(5).build();
```

> These markers drive compile-time synthesis, implemented in the compiler, not in
> mType source: the language has no runtime metaprogramming. They carry no
> `@Retention`, so like any annotation without one they stay on the class and
> reflection sees them (`Class::forName("Config").hasAnnotation("Builder")`).

## User-Defined Annotations

Declare with `annotation`:

```mtype
@Retention(RUNTIME)
@Target([METHOD])
annotation Logged {
    string level = "info";
}

annotation Timeout {
    int ms;
}
```

Apply with `@Name(field = value)` named-argument syntax:

```mtype
class Service {
    @Timeout(ms = 5000)
    public function ping(): void {
        print("ping");
    }
}
```

Parameter types include `int`, `float`, `bool`, `string`, nullable reference
types such as `string?`, `Class`, `Class[]`, and homogeneous primitive/string
arrays: `int[]`, `float[]`, `bool[]`, and `string[]`.

```mtype
@Retention(RUNTIME)
annotation Uses {
    Class[] types;
    int[] weights;
    float[] ratios = [1, 2.5];
    bool[] flags;
    string[] names;
    string? optional = null;
}

class A { }
class B { }

@Uses(
    types = [A, B],
    weights = [3, 5],
    flags = [true, false],
    names = ["left", "right"]
)
class Target { }
```

Array literals must be homogeneous. `int` values can be widened to `float`
values, including for `float[]` parameters. A single `Class` value can be used
where a `Class[]` parameter is expected. Empty array literals are accepted and
typed from the declared annotation parameter.

An interface method and its parameters take annotations as a class method and
its parameters do (MYT-651): they are checked against `@Target` (`METHOD` and
`PARAMETER`), the defaults are filled in, and reflection lists them
(`Method.getAnnotations()`, `Parameter.getAnnotations()`), also from a `.mtc`
or a `.mtcLib`.

```mtype
interface Repository {
    @Timeout(ms = 100)
    function find(@Logged int id): string;
}
```

Arbitrary object instances are not valid annotation parameter values. Use
compile-time-representable values such as primitives, strings, `Class`, and
`Class[]`.

## Reading Annotations at Runtime

Reflection sees every annotation except those declared `@Retention(SOURCE)`, which the compiler strips. An annotation declared without `@Retention` is kept, like `@Retention(RUNTIME)`. The samples below are test fixtures (`mType/tests/testFiles/docExamples/annotations/`); the `//` comments are their output.

```mtype fixture=annotations/retention.mt
import * from "lib/reflect/Class.mt";

@Retention(SOURCE)
annotation Draft { }

@Retention(RUNTIME)
annotation Ready { }

annotation Plain { }

@Draft
@Ready
@Plain
class Doc { }

Class c = Class::forName("Doc");
print(c.hasAnnotation("Draft"));   // false: SOURCE is stripped at compile time
print(c.hasAnnotation("Ready"));   // true
print(c.hasAnnotation("Plain"));   // true: no @Retention is kept too
```

Parameters are read through typed accessors on `Annotation` (`getInt`, `getStringArray`, `getClassValues`, ...; see [Reflection](../stdlib/reflect.md#annotations)). An omitted parameter reads as its default:

```mtype fixture=annotations/arrayParameters.mt
import * from "lib/reflect/Class.mt";

annotation Uses {
    Class[] types;
    int[] weights;
    float[] ratios = [1, 2.5];
    string[] names;
    string? optional = null;
}

class A { }

class B { }

@Uses(types = [A, B], weights = [3, 5], names = ["left", "right"])
class Target { }

Annotation? uses = Class::forName("Target").getAnnotation("Uses");
if (uses != null) {
    Class[] types = uses.getClassValues("types");
    print(types[0].getName() + " " + uses.getClassNames("types")[1]);   // A B
    print(uses.getIntArray("weights")[1]);                              // 5
    print(uses.getFloatArray("ratios")[1]);                             // 2.5: the default
    print(uses.getStringArray("names")[0]);                             // left
    print(uses.isNull("optional"));                                     // true
}
```

## See Also

- [Reflection](../stdlib/reflect.md)
- [`mtest`](../stdlib/mtest.md) — `@Test` and lifecycle annotations.
