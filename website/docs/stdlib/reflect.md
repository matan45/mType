---
title: Reflection
sidebar_position: 8
---

# Reflection

`lib/reflect/` provides reflection over every type, and the fields, methods, constructors, parameters and annotations of classes and interfaces, in the style of Java's `java.lang.reflect`. Every sample on this page is a test fixture (`mType/tests/testFiles/docExamples/reflect/`): it runs as shown, and the `//` comments are its output.

## Types and imports

| Type | Role |
|---|---|
| `Class` | Any type: a class, interface, array, primitive, value class or type parameter. |
| `Field` | A field of a class. |
| `Method` | A method of a class or interface. |
| `Constructor` | A constructor of a class. |
| `Parameter` | A parameter of a method or constructor. |
| `Annotation` | An annotation on a class, interface, field, method, constructor or parameter. |
| `AccessibleObject` | The base of `Field`, `Method` and `Constructor`: `setAccessible`, `isAccessible`. |
| `Modifier` | The modifier bits and their `is*` tests. |
| `Library` | A loaded `.mtcLib`, or the main program: its classes and interfaces, classes by annotation; `load(path)` and `unload(name)`. |
| `Array` | Arrays of a type known at run time: `newInstance`, `getLength`, `get`, `set` (`lib/reflect/Array.mt`). |

A program that only calls `getClass()` needs no import: the compiler [brings the library in](#getclass-without-an-import). To name the other types, or to call `Class::forName`, `import * from "lib/reflect/Class.mt";` is enough: `Class.mt` holds `Class`, `Field`, `Method`, `Constructor`, `Parameter`, `Annotation` and `Library` (they name each other, and an import cycle is an error), and it imports `AccessibleObject`, `Modifier` and the exceptions reflection throws. `Field.mt`, `Method.mt`, `Constructor.mt`, `Parameter.mt`, `Annotation.mt` and `Library.mt` import it, so importing any of them works too; `Array` is in `Array.mt`, which imports `Class.mt`. A primitive literal is not an `Object` in mType: pass a box (`new Int(5)`) where a reflection method takes an `Object`, and put boxes into its `Object[]` arguments.

## Getting a Class

`Class::forName` accepts every kind of type: a class (`"Holder"`), a closed generic (`"Holder<Int>"`), an interface, a primitive (`"int"`, `"void"`), an array (`"int[]"`, `"Holder<Int>[]"`). An unknown name throws `ClassNotFoundException`.

```mtype fixture=reflect/forNameKinds.mt
import * from "lib/reflect/Class.mt";
import * from "lib/primitives/Int.mt";

interface Drawable {
    function draw(): int;
}

class Holder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }
}

Class open = Class::forName("Holder");
Class closed = Class::forName("Holder<Int>");
print(open.getName() + " generic=" + open.isGeneric() + " closed=" + open.isClosed());  // Holder generic=true closed=false
print(closed.getName() + " closed=" + closed.isClosed());                               // Holder<Int> closed=true
print(Class::forName("Drawable").isInterface());                                        // true
print(Class::forName("int").isPrimitive());                                             // true
Class? element = Class::forName("int[]").getComponentType();                          // null for a non-array
if (element != null) {
    print(element.getName());                                                           // int
}
```

Every value answers `getClass()` with its runtime class, whatever its static type: an object or value object its class (closed for a generic instance), a raw `int`, `float`, `bool` or `string` its box class, an array its array `Class`, a lambda the one `lambda` class (its interface answers `isInstance`), a promise the built-in `Promise` class. `getClass()` is built in: it compiles to one native call, and `Object.getClass()` is final. On `null` it throws a `NullPointerException` a `catch` can take, as any other method does.

```mtype fixture=reflect/getClassOfValues.mt
import * from "lib/reflect/Class.mt";
import * from "lib/primitives/Int.mt";

interface Shape {
    function area(): int;
}

class Square implements Shape {
    public function area(): int {
        return 4;
    }
}

Shape s = new Square();
int[] counts = new int[3];
int n = 5;
print(s.getClass().getName());                          // Square: the runtime class
print(s.getClass() == Class::forName("Square"));        // true: one Class per type
print(counts.getClass().getName());                     // int[]
print(n.getClass().getName());                          // Int: a raw int's box class
```

### getClass() without an import

When a program (or a file it imports) calls `getClass()` with no arguments (on a value, or bare in an instance method) and imports `lib/reflect` nowhere, the compiler adds the import of `Class.mt` itself, as if it stood at the top of the main file. All of its names are then usable, `Class c = x.getClass();` included. A program without such a call is not affected. The library is looked for in this order:

1. the library folder of a standard library file the program already imports,
2. the project's search paths, then its aliases by name,
3. the folder in the environment variable `MTYPE_LIB`,
4. the `lib` folder beside the `mType` executable (the release archives have one).

A library folder holds `reflect/Class.mt` or, as mTypeLib does, `core/reflect/Class.mt`. The library is compiled in: a `.mtc`, a `.mtcLib` and a `--build --exe` program run without it.

| Error | Fix |
|---|---|
| `getClass() returns a Class: import lib/reflect/Class.mt to use it (...)` | No library was found. The text in parentheses is the import to add when there is a library folder above the file, else what was searched. |
| `class 'Field' has the name of a class of the reflection library (...)` | The library's classes are ordinary classes, so a program that calls `getClass()` cannot declare its own `Class`, `Field`, `Method`, `Exception`, ... Rename it. |
| `two standard libraries in one program: ...` | Files of two copies of the library are imported. Import everything from one. |

## Kinds and assignability

| Method | True for |
|---|---|
| `isInterface()` | an interface, open or closed |
| `isArray()` | an array; `getComponentType()` is its element type |
| `isPrimitive()` | `int`, `float`, `bool`, `string`, `void` |
| `isValueClass()` | a `value class` (`Int`, `String`, or your own) |
| `isTypeParameter()` | a type parameter such as `T` of `Holder` |
| `isGeneric()` / `isClosed()` | a generic class or interface / a closed one (`Holder<Int>`) |
| `isAbstract()`, `isFinal()` | an abstract class / a final class (value classes are final) |

`isAssignableFrom(other)` follows superclasses and interfaces transitively and compares closed generics by their arguments. Arrays are invariant, `Object` accepts every array and interface, and a primitive accepts only itself (`int` and `Int` differ; `getBoxedType()` and `getUnboxedType()` go between them). `isInstance(x)` is `x isClassOf` the type; `null` is never an instance. `getBounds()` gives a type parameter's bounds (`[Object]` when none is declared). `newInstance()` runs the no-argument constructor.

```mtype fixture=reflect/assignability.mt
import * from "lib/reflect/Class.mt";
import * from "lib/primitives/Int.mt";

interface Animal { }

class Dog implements Animal { }

class Puppy extends Dog { }

Class animal = Class::forName("Animal");
Class dog = Class::forName("Dog");
print(animal.isAssignableFrom(Class::forName("Puppy")));               // true: through Dog
print(dog.isAssignableFrom(animal));                                   // false
print(dog.isInstance(new Puppy()));                                    // true
print(Class::forName("Dog[]").isAssignableFrom(Class::forName("Puppy[]")));  // false: arrays are invariant
Class? boxed = Class::forName("int").getBoxedType();                    // null for a non-primitive
if (boxed != null) {
    print(boxed.getName());                                            // Int
}
```

## Listing and looking up members

`getDeclaredFields()`, `getDeclaredMethods()` and `getDeclaredConstructors()` list the class's own members at every access level. `getFields()` and `getMethods()` list the public ones including inherited ones (a field declared closer to the class hides one of the same name farther up; an override hides the method it overrides). `getField(name)` / `getDeclaredField(name)` find one field.

```mtype fixture=reflect/listMethods.mt
import * from "lib/reflect/Class.mt";

class Base {
    public function hello(): string {
        return "base";
    }
}

class Service extends Base {
    private int calls;

    public function ping(): int {
        return 1;
    }

    private function reset(): void {
        this.calls = 0;
    }
}

Class c = Class::forName("Service");
Method[] own = c.getDeclaredMethods();
for (Method m : own) {
    print(m.getName() + " public=" + m.isPublic());   // ping public=true, then reset public=false
}
Method hello = c.getMethod("hello", 0);
print(hello.getDeclaringClass().getName());          // Base: an inherited public method
```

`getMethod(name, Class[])` returns the method with exactly these parameter types (`int` and `Int` differ); failing that, the one whose parameters these are the erasure of (`Object` for `T`, `Holder` for `Holder<Int>`) or, looked up through a closed generic type, its type arguments (`Int` for `T` of `Holder<Int>`). `getMethod(name, n)` returns the one method with `n` parameters, and throws `IllegalArgumentException` when more than one visible signature has that many. `getDeclaredMethod`, `getConstructor` and `getDeclaredConstructor` have the same two forms. `getDeclaringClass()` of a member is the class that declares it, also when the member was reached through a subclass; through a closed generic type it is that type (see [Closed generic types](#closed-generic-types)).

```mtype fixture=reflect/lookupByTypes.mt
import * from "lib/reflect/Class.mt";

class Label { }

class Printer {
    public function show(int x): string {
        return "int";
    }

    public function show(Label l): string {
        return "label";
    }
}

Class c = Class::forName("Printer");
Class[] labelOnly = [Class::forName("Label")];
Method show = c.getMethod("show", labelOnly);
print(show.getParameterTypeNames()[0]);                                   // Label
print(c.getMethod(show.getName(), show.getParameterTypes()) == show);     // true
try {
    Method _either = c.getMethod("show", 1);
} catch (IllegalArgumentException e) {
    print(e.getMessage());   // Method show is ambiguous: show(int), show(Label). Use getMethod(name, Class[]) to pick one.
}
```

An interface's `Class` lists its methods (`getDeclaredMethods()` its own, `getMethods()` inherited ones too): each is public and abstract, and `invoke` runs the receiver's implementation. An interface method reports `isAsync()` (with the ASYNC modifier bit) and its own and its parameters' annotations, as a class method does, also from a `.mtc` or a `.mtcLib`. An interface has no fields, constructors or superclass; `getInterfaces()` gives the interfaces it extends.

## Member types

Member types are `Class` objects; the declared spelling is under a `*Name()` method:

| `Class` form | String form | Also |
|---|---|---|
| `Field.getType()` | `getTypeName()` | `isNullable()`: declared `?` |
| `Method.getReturnType()` | `getReturnTypeName()` | `isReturnNullable()`; `void` is a primitive `Class` |
| `Method.getParameterTypes()`, `Constructor.getParameterTypes()` | `getParameterTypeNames()` | |
| `Parameter.getType()` | `getTypeName()` | `isNullable()` |
| `Class.getInterfaces()` | `getInterfaceNames()` | |
| `Class.getTypeParameters()`, `Method.getTypeParameters()` | `getTypeParameterNames()` | `Method.isGeneric()`: declares type parameters |

Through an open class, a bare type parameter is its own mirror, and a type that mentions one is erased in the `Class` form, as Java's `getReturnType` does: `Holder<T>` gives the raw `Holder`, `T[]` the erasure of `T` plus `[]`. Names are canonical (`"Holder<Int>"`, `"int[]"`), and `Class.toString()` is `getName()`. A `Class` carries no `?`: a field of type `Holder<Label?>` has the type `Holder<Label>`, the class of every `new Holder<Label?>()`, and its `getTypeName()` is `"Holder<Label?>"`.

An async method's `Promise<X>` result, and a field or parameter of that type, is the built-in `Promise` class: final, a subtype of `Object`, with no members and one type parameter `T`. `Promise<Done>` is closed (`getTypeArguments()` gives `[Done]`, `Class::forName("Promise<Done>")` is the same object), and `Promise<T>` through an open class erases to `Promise`. `isInstance` accepts any promise, since a promise does not record its `T`; `newInstance()` refuses. A promise is an argument like any other object: `invoke`, `Constructor.newInstance` and `Field.set` take one for a `Promise<X>` or an `Object`. A class your program declares named `Promise` takes its place.

```mtype fixture=reflect/memberTypes.mt
import * from "lib/reflect/Class.mt";

class Holder<T> {
    public T item;
    public Holder<T>? next;
    public int[] counts;

    public constructor(T item) {
        this.item = item;
        this.next = null;
        this.counts = new int[0];
    }
}

Class h = Class::forName("Holder");
print(h.getDeclaredField("item").getType().isTypeParameter());   // true: Holder's T
Field next = h.getDeclaredField("next");
print(next.getType().getName());                                  // Holder: erased
print(next.getTypeName());                                        // Holder<T>: as declared
print(next.isNullable());                                         // true
print(h.getDeclaredField("counts").getType().getName());          // int[]
```

### Closed generic types

Through a closed generic type, members report the type arguments where the declaration names a type parameter of the class: a field `T item` of `Holder<Int>` has type `Int`, a `T[]` is `Int[]` and a `Holder<T>` the closed `Holder<Int>`; a method's own type parameters stay type variables. Such a member is declared by the closed type (`getDeclaringClass()` is `Holder<Int>`), so `Holder<Int>`, `Holder<String>` and `Holder` each have their own `Field` of one field. A member inherited from a generic superclass is seen as the subclass extends it: through `class Names extends Holder<String>`, `item` is a `String` declared by `Holder<String>` (also through an open generic subclass that extends `Holder<String>`). `getGenericSuperclass()` and `getGenericInterfaces()` give that view of the supertypes, as Java's do: `Names` gives `Holder<String>` and `ArrayList<String>` gives `AbstractList<String>` and `[List<String>]`; one that still names a type parameter is raw (the open `Sub<T> extends Holder<T>` gives `Holder`). `getSuperclass()` stays raw (`Holder`), and `getInterfaces()` does not apply the type's arguments. A static member is one member of the class, declared by the open class. `invoke` and `Field.set` check a value for a type parameter against the type argument (a `T` parameter of `Holder<Int>` takes an `Int`). The `*Name()` accessors keep the declared spelling (`"T"`).

```mtype fixture=reflect/closedViews.mt
import * from "lib/reflect/Class.mt";
import * from "lib/primitives/Int.mt";
import * from "lib/primitives/String.mt";

class Holder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }

    public function swap(T next): T {
        T old = this.item;
        this.item = next;
        return old;
    }
}

class Names extends Holder<String> {
    public constructor() : super(new String("a")) { }
}

Class closed = Class::forName("Holder<Int>");
Field item = closed.getField("item");
print(item.getType().getName());                                // Int: the type argument
print(item.getDeclaringClass().getName());                      // Holder<Int>
print(item != Class::forName("Holder").getField("item"));       // true: the closed type's own
print(closed.getMethod("swap", 1).getReturnType().getName());   // Int
Field inherited = Class::forName("Names").getField("item");
print(inherited.getType().getName() + " " + inherited.getDeclaringClass().getName());   // String Holder<String>
Class? declared = Class::forName("Names").getGenericSuperclass();
if (declared != null) {
    print(declared.getName() + " " + (declared == inherited.getDeclaringClass()));     // Holder<String> true
}
Object[] args = new Object[1];
args[0] = new String("text");
try {
    closed.getMethod("swap", 1).invoke(new Holder<Int>(new Int(1)), args);
} catch (IllegalArgumentException e) {
    print(e.getMessage());   // Argument 1 of Holder<Int>.swap(Int): expected Int, got String
}
```

## Modifiers

`getModifiers()` on a `Class`, `Field`, `Method` or `Constructor` returns bits that `Modifier` tests: `PUBLIC` (1), `PRIVATE` (2), `PROTECTED` (4), `STATIC` (8), `FINAL` (16), `ABSTRACT` (32), `ASYNC` (64), `SYNTHETIC` (128, the compiler's `equals`/`hashCode`), `VALUE` (256), `INTERFACE` (512). Members also have `isPublic()`, `isPrivate()`, `isProtected()`, `isStatic()`, `isFinal()`.

```mtype fixture=reflect/modifiers.mt
import * from "lib/reflect/Class.mt";

abstract class Shape {
    protected static final int SIDES = 0;

    public abstract function area(): int;
}

Class c = Class::forName("Shape");
int mods = c.getDeclaredField("SIDES").getModifiers();
print(Modifier::isProtected(mods));            // true
print(Modifier::isStatic(mods));               // true
print(Modifier::isFinal(mods));                // true
print(c.isAbstract());                         // true
print(Modifier::isAbstract(c.getModifiers()));  // true
```

## Parameters

`Method.getParameters()` and `Constructor.getParameters()` return a `Parameter` per declared parameter (not `this`): its index, name, type, nullability and annotations.

```mtype fixture=reflect/parameters.mt
import * from "lib/reflect/Class.mt";

annotation NotEmpty { }

class Label { }

class Greeter {
    public function greet(@NotEmpty string name, Label? label): string {
        return name;
    }
}

Method greet = Class::forName("Greeter").getMethod("greet", 2);
for (Parameter p : greet.getParameters()) {
    print(p.getIndex() + " " + p.getName() + ": " + p.getTypeName() + " nullable=" + p.isNullable() +
          " annotations=" + p.getAnnotations().length);
}
// 0 name: string nullable=false annotations=1
// 1 label: Label nullable=true annotations=0
```

## Field access

`Field.get(instance)` reads a field and `Field.set(instance, value)` writes it, for fields of any type:

- **Static fields** take `null` as the receiver (any receiver is ignored, as in Java).
- **Instance fields** need an instance of the declaring class; `null` or an object of another class throws `IllegalArgumentException`. The slot is the declaring class's own, so the `Field` of a shadowed `Base.tag` reads and writes `Base`'s slot. A field of a value-class instance can be read; writing one throws `UnsupportedOperationException` (value objects are copied, so the write would be lost).
- **Values** are converted as an `invoke` argument is: `int` widens to `float`, `int` and `Int` box and unbox, a lambda fits a field of the interface it was made for (one made for no interface fits any functional one), `null` only goes into a field declared `?`. A field of type `T` takes the type argument of the closed type it was looked up through (`Int` for `Holder<Int>`), else anything. Anything else throws `IllegalArgumentException` and the field keeps its value.
- **Access**: a private or protected field needs `setAccessible(true)` first (reflection has no caller context, so protected is treated like private), otherwise `IllegalAccessException`.
- **Final fields**: an instance final can be written only after `setAccessible(true)`; a static final is never written (`IllegalAccessException`), because its class initializer owns it and annotation arguments fold its value at compile time.

```mtype fixture=reflect/fieldGetSet.mt
import * from "lib/reflect/Class.mt";
import * from "lib/primitives/Int.mt";

class Account {
    private int balance;
    public final int id;

    public constructor(int id) {
        this.id = id;
        this.balance = 10;
    }
}

Account account = new Account(1);
Class c = Class::forName("Account");
Field balance = c.getDeclaredField("balance");
balance.setAccessible(true);          // private: setAccessible(true) first
balance.set(account, new Int(25));    // the Int unboxes into the int field
print(balance.get(account));          // 25

Field id = c.getField("id");
id.setAccessible(true);               // an instance final needs it too
id.set(account, new Int(2));
print(id.get(account));               // 2
```

```mtype fixture=reflect/staticFields.mt
import * from "lib/reflect/Class.mt";
import * from "lib/primitives/Int.mt";

class Config {
    public static int retries = 3;
    public static final int MAX = 10;
}

Field retries = Class::forName("Config").getField("retries");
retries.set(null, new Int(5));                     // a static field: null receiver
print(retries.get(null) + " " + Config::retries);  // 5 5
Field max = Class::forName("Config").getField("MAX");
max.setAccessible(true);
try {
    max.set(null, new Int(11));
} catch (IllegalAccessException e) {
    print(e.getMessage());   // Cannot modify static final field Config.MAX
}
```

```mtype fixture=reflect/fieldSetTypeChecked.mt
import * from "lib/reflect/Class.mt";

class Tag { }

class Box {
    public int n;

    public constructor() {
        this.n = 0;
    }
}

Box box = new Box();
try {
    Class::forName("Box").getField("n").set(box, new Tag());
} catch (IllegalArgumentException e) {
    print(e.getMessage());   // Cannot set field Box.n of type int to Tag
}
print(box.n);                // 0: unchanged
```

## Invocation

`Method.invoke(instance, args)` runs exactly the method its `Method` denotes, with the arguments in an `Object?[]` (an `Object[]` is one too; `Constructor.newInstance` takes the same):

- An instance method dispatches on the receiver's class, so a `Method` of a base class runs a subclass's override, as in Java and C#; a private or final method does not dispatch. A `Method` of an interface runs the receiver's implementation.
- A static method runs with `invoke(null, args)`; a receiver passed anyway is ignored.
- Value-class receivers work (`Int`, `String`, your own); a method that changes `this` changes a copy.
- The arguments are converted as a compiled call converts them (as for `Field.set` above); a `T` parameter of a method looked up through a closed generic type takes the type argument. A null receiver for an instance method, a receiver of another class, a wrong number of arguments or an argument that does not fit throws `IllegalArgumentException` before the method runs.
- An async method returns its `Promise`.

```mtype fixture=reflect/invokeMethods.mt
import * from "lib/primitives/Int.mt";
import * from "lib/reflect/Class.mt";

class Calc {
    public function add(int a, int b): int {
        return a + b;
    }

    public static function twice(int x): int {
        return x * 2;
    }
}

Class c = Class::forName("Calc");
Object[] args = new Object[2];
args[0] = new Int(2);
args[1] = new Int(3);
print(c.getMethod("add", 2).invoke(new Calc(), args));   // 5
Object[] one = new Object[1];
one[0] = new Int(21);
print(c.getMethod("twice", 1).invoke(null, one));        // 42: static, null receiver
```

`Constructor.newInstance(args)` runs exactly its constructor, with the same checks. A constructor looked up through a closed generic type makes that type, checks its arguments against the type arguments, and is declared by that type. `Class.newInstance()` runs the no-argument constructor: a non-public one throws `IllegalAccessException`, a class without one `InstantiationException`. A value class comes back as a value object, as `new` makes it.

```mtype fixture=reflect/constructors.mt
import * from "lib/reflect/Class.mt";
import * from "lib/primitives/Int.mt";

class Pair<T> {
    public T first;

    public constructor(T first) {
        this.first = first;
    }
}

Constructor ctor = Class::forName("Pair<Int>").getConstructor(1);
Object[] args = new Object[1];
args[0] = new Int(7);
Object made = ctor.newInstance(args);
print(made.getClass().getName());            // Pair<Int>
print(ctor.getDeclaringClass().getName());   // Pair<Int>: the closed type
```

An exception thrown by the invoked method or constructor arrives wrapped in an `InvocationTargetException`, as in Java and C#: `getCause()` is what the target threw, the message is its type and message, and the stack trace is the cause's. Errors of the reflective call itself (`IllegalArgumentException`, `IllegalAccessException`, `NoSuchMethodException`, `InstantiationException`) are not wrapped, and an async method's rejected `Promise` carries the original exception.

```mtype fixture=reflect/invocationTargetException.mt
import * from "lib/reflect/Class.mt";

class Worker {
    public function run(): void {
        throw new IllegalStateException("bad state");
    }
}

Method run = Class::forName("Worker").getMethod("run", 0);
try {
    run.invoke(new Worker(), new Object[0]);
} catch (InvocationTargetException e) {
    print(e.getMessage());           // IllegalStateException: bad state
    Exception? cause = e.getCause();
    if (cause != null) {
        print(cause.getMessage());   // bad state
    }
}
```

The target runs in the program that holds it, so reflection works across a `.mtcLib` boundary both ways. `invoke` of `toString`, `equals`, `hashCode` or `getClass` on a class that does not declare it gives `Object`'s answer, as a direct call does.

`Method.invoke`, `Constructor.newInstance`, `Field.get` and `Field.set` are `final`. When the receiver's static type is `Method`, `Constructor` or `Field`, the compiler calls the engine function behind each one directly, so the call pushes no frame of its own and costs about a third less. The behaviour is the same, including a null receiver (`NullPointerException`: "Cannot call method 'invoke' on null object"). It shows in two places:

- A stack trace has no `Method::invoke` or `Constructor::newInstance` line. The invoked method's own line names the line of the reflective call instead, where it used to show a meaningless location.
- A debugger does not step into `Class.mt` for these calls.

## Arrays

`Array` (`lib/reflect/Array.mt`, which imports `Class.mt`) makes and accesses arrays whose type is known only at run time, as Java's `java.lang.reflect.Array`. `Array::newInstance(componentType, length)` makes a `componentType[length]`: its `getClass()` is `Class::forName(componentType.getName() + "[]")`, object elements start as `null` and primitive ones as `0`, `0.0`, `false` or `""`. `getLength(array)`, `get(array, index)` and `set(array, index, value)` work on any array; `get` returns a primitive unboxed, as `Field.get` does. `set` converts the value as `Field.set` does and makes the checks of a compiled store, so an element of a subclass fits an array of its base class. A null or non-array argument, a value that does not fit, a negative length or a `void`, lambda or type-parameter component throws `IllegalArgumentException`, and an index out of range `IndexOutOfBoundsException`. Multi-dimensional creation (an array component) is not supported yet (`UnsupportedOperationException`); `get` on a multi-dimensional array returns a row, which is a view of the array, and `set` cannot replace one.

```mtype fixture=reflect/arrays.mt
import * from "lib/reflect/Array.mt";
import * from "lib/primitives/Int.mt";

class Animal {
    public string name;

    public constructor(string name) {
        this.name = name;
    }
}

class Dog extends Animal {
    public constructor(string name) : super(name) { }
}

Class animal = Class::forName("Animal");
Object herd = Array::newInstance(animal, 3);
print(herd.getClass().getName());                                   // Animal[]
print(herd.getClass() == Class::forName(animal.getName() + "[]"));  // true
Array::set(herd, 0, new Dog("rex"));                                // a subclass fits
Animal[] typed = (Animal[]) herd;
print(typed[0].name + " " + Array::getLength(herd));                // rex 3
Object counts = Array::newInstance(Class::forName("int"), 2);
Array::set(counts, 1, new Int(41));                                 // unboxed into the int[]
print(Array::get(counts, 1));                                       // 41
try {
    Array::set(counts, 2, new Int(1));
} catch (IndexOutOfBoundsException e) {
    print(e.getMessage());   // Array index out of bounds: 2 for array of size 2
}
```

## Annotations

An annotation is visible to reflection unless it is declared `@Retention(SOURCE)` (see [Annotations](../language/annotations.md#reading-annotations-at-runtime)). Every target has the same lookups: `getAnnotations()`, `getAnnotation(name)` (`null` when absent) and `hasAnnotation(name)`, on `Class`, `Field`, `Method`, `Constructor` and `Parameter`. An `Annotation` has `getName()` and typed getters for its parameters:

| Method | Returns |
|---|---|
| `getInt(key)`, `getFloat(key)`, `getBool(key)`, `getString(key)` | the scalar value (`getFloat` also accepts an `int` parameter) |
| `getIntArray(key)`, `getFloatArray(key)`, `getBoolArray(key)`, `getStringArray(key)` | the array value |
| `getClassValue(key)`, `getClassValues(key)` | the `Class` / `Class[]` a class-valued parameter names |
| `getClassName(key)`, `getClassNames(key)` | the class names as written |
| `isNull(key)`, `hasParameter(key)`, `getParameterKeys()` | a `null` value / a parameter's presence / the keys |
| `getMeta(name)`, `hasMeta(name)` | a meta-annotation on the annotation's declaration (`@Retention`, `@Target`) |
| `toObject()` | the annotation as an object (below) |

A missing key, or a key of another type, throws `IllegalArgumentException`.

```mtype fixture=reflect/readAnnotations.mt
import * from "lib/reflect/Class.mt";

annotation Timeout {
    int ms = 1000;
}

annotation Column {
    string name;
}

class Service {
    @Column(name = "id")
    public int id;

    public constructor() {
        this.id = 0;
    }

    @Timeout(ms = 50)
    public function ping(): int {
        return this.id;
    }
}

Class c = Class::forName("Service");
Annotation? timeout = c.getMethod("ping", 0).getAnnotation("Timeout");
if (timeout != null) {
    print(timeout.getName() + " " + timeout.getInt("ms"));   // Timeout 50
}
Annotation[] onId = c.getField("id").getAnnotations();
print(onId[0].getString("name"));                            // id
print(c.getAnnotation("Timeout") == null);                   // true: absent is null
```

```mtype fixture=reflect/annotationClassValues.mt
import * from "lib/reflect/Class.mt";

interface Plugin { }

class Engine { }

class Helper { }

annotation Uses {
    Class main;
    Class[] helpers;
}

@Uses(main = Engine, helpers = [Helper, Plugin])
class App { }

Annotation? uses = Class::forName("App").getAnnotation("Uses");
if (uses != null) {
    print(uses.getClassValue("main") == Class::forName("Engine"));   // true
    Class[] helpers = uses.getClassValues("helpers");
    print(helpers[1].getName() + " " + helpers[1].isInterface());    // Plugin true
    print(uses.getClassName("main"));                                // Engine: the name as written
}
```

A class annotation whose type is declared `@Inherited` is also seen on subclasses, as in Java: `getAnnotations()`, `getAnnotation(name)` and `hasAnnotation(name)` include it (nearest superclass first; a class's own annotation of the same type wins), while `getDeclaredAnnotations()` and `getDeclaredAnnotation(name)` see only the class's own. Interfaces and members never inherit annotations. `@Inherited` can only be applied to an annotation declaration.

```mtype fixture=reflect/inheritedAnnotations.mt
import * from "lib/reflect/Class.mt";

@Inherited
annotation Entity {
    string table = "default";
}

annotation Audited { }

@Entity(table = "base")
@Audited
class Base { }

class Child extends Base { }

Class child = Class::forName("Child");
print(child.hasAnnotation("Entity"));                // true: Entity is @Inherited
print(child.hasAnnotation("Audited"));               // false
print(child.getDeclaredAnnotations().length);        // 0: Child declares none
Annotation? entity = child.getAnnotation("Entity");
if (entity != null) {
    print(entity.getString("table"));                // base
}
```

`toObject()` returns the annotation as an object with one public final field per parameter, default values filled in and class values as `Class`. Its class is named after the annotation but is not a registered class, so read its fields through reflection. The same object comes back on every call.

```mtype fixture=reflect/annotationToObject.mt
import * from "lib/reflect/Class.mt";

class Home { }

annotation Route {
    string path;
    int weight = 5;
    Class handler;
}

@Route(path = "/home", handler = Home)
class Page { }

Annotation? route = Class::forName("Page").getAnnotation("Route");
if (route != null) {
    Object o = route.toObject();
    Class type = o.getClass();
    print(type.getName());                                          // Route
    print(type.getField("path").get(o));                            // /home
    print(type.getField("weight").get(o));                          // 5: the default
    print(type.getField("handler").get(o) == Class::forName("Home"));  // true: a Class
    print(route.toObject() == o);                                   // true: one object
}
```

## Identity and lifetime

Each type, field, method, constructor and annotation has exactly one reflection object per interpreter, so `==` compares them; a member reached through a subclass is the same object as the one reached through its declaring class (through a generic superclass, the declaring class as the subclass extends it). A member reached through a closed generic type is that type's own object. Script code cannot create a `Class`, `Field`, `Method`, `Constructor` or `Annotation` (their constructors are private), and the reflection natives refuse one that reflection did not create. Because a member has one object, `setAccessible(true)` applies to every holder of it.

```mtype fixture=reflect/identity.mt
import * from "lib/reflect/Class.mt";
import * from "lib/primitives/Int.mt";

class Holder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }
}

Class closed = Class::forName("Holder<Int>");
print(closed == new Holder<Int>(new Int(7)).getClass());   // true
print(closed == Class::forName("Holder< Int >"));          // true: the same type
print(closed != Class::forName("Holder"));                 // true: open and closed differ
Field item = closed.getField("item");
print(item == closed.getField("item"));                    // true: one Field per field and type
print(item != Class::forName("Holder").getField("item"));  // true: the closed type's own (MYT-558)
```

A rebuild of the environment (`ScriptInterpreter::resetForRebuild`) and the unload of a library retire the reflection objects of the types they replace or remove; using one afterwards throws an `IllegalStateException` whose message starts with "Stale reflection handle". Ask for the class again to get a new one.

## Errors

A failed reflective operation throws a typed exception from `lib/exceptions/` that a script can catch; `Class.mt` imports them.

| Failure | Exception |
|---|---|
| `Class::forName` of an unknown or malformed name | `ClassNotFoundException` |
| a missing field, or a non-public one through `getField` | `NoSuchFieldException` |
| a missing method or constructor, or a non-public one through `getMethod` / `getConstructor` | `NoSuchMethodException` |
| reading, writing or invoking a private or protected member without `setAccessible(true)`; writing a final field (a static final always) | `IllegalAccessException` |
| `newInstance` of an abstract class; `Class.newInstance()` of an interface, array, primitive, type parameter or a class without a no-argument constructor | `InstantiationException` |
| the invoked method or constructor threw (`getCause()` is what it threw) | `InvocationTargetException` |
| a bad argument: an ambiguous lookup by parameter count, an annotation key that is missing or of another type, a receiver, argument or field value that does not fit, `null` where it is not allowed, a reflection object not created by reflection | `IllegalArgumentException` |
| `Field.set` on a field of a value-class instance; `Array::newInstance` of an array component | `UnsupportedOperationException` |
| `Array::get` / `Array::set` with an index out of range | `IndexOutOfBoundsException` |
| a `Class`, `Field`, `Method`, `Constructor` or `Library` kept from before its library was unloaded, or from before a rebuild; `getClass()` on an object of an unloaded library | `IllegalStateException` |

All but `IllegalArgumentException`, `UnsupportedOperationException`, `IndexOutOfBoundsException` and `IllegalStateException` extend `ReflectiveOperationException`, which extends `RuntimeException` (as those four do).

```mtype fixture=reflect/errors.mt
import * from "lib/reflect/Class.mt";

class Service { }

try {
    Method _m = Class::forName("Service").getMethod("absent", 0);
} catch (NoSuchMethodException e) {
    print(e.getMessage());   // Method not found: absent
}
try {
    Class _c = Class::forName("Nope");
} catch (ClassNotFoundException e) {
    print(e.getMessage());   // Class not found: Nope
}
try {
    Field _f = Class::forName("Service").getField("missing");
} catch (ReflectiveOperationException e) {
    print(e.getMessage());   // Field not found: missing
}
```

## Libraries and discovery

A library is a loaded `.mtcLib`. Everything else (the program compiled from source or run from a `.mtc`, the stdlib it imports, `Object`) is the main program, `Library::MAIN` (`"<main>"`). `Library::getLoaded()` lists the main program first, then the loaded libraries by name. A `Library` lists its classes and its interfaces, by name and without compiler-internal ones, and its classes that carry an annotation; `Library::findClassesWithAnnotation(name)` searches the whole program (as `hasAnnotation`: an `@Inherited` annotation of a superclass counts). `Class.getLibrary()` is the library of a class or interface (`null` for an array, a primitive or a type parameter), and `getSourceFile()` the file that declares it, also from a `.mtc` or from a `.mtcLib` whose sources are gone (the debug locations of its code record it); `""` when unknown. `lib/mtest`'s `TestRunner.discover()` finds its suites this way.

```mtype fixture=reflect/discovery.mt
import * from "lib/reflect/Class.mt";
import * from "lib/primitives/String.mt";

annotation Plugin {
}

@Plugin
class Exporter { }

@Plugin
class Importer { }

class Helper { }

Library main = Library::getLoaded()[0];
print(main.getName() + " " + main.isMainProgram());     // <main> true
Class[] plugins = Library::findClassesWithAnnotation("Plugin");
for (Class plugin : plugins) {
    print(plugin.getName());                             // Exporter, then Importer
}
Class helper = Class::forName("Helper");
print(helper.getLibrary() == main);                      // true
print(helper.getSourceFile().endsWith("discovery.mt"));  // true: where it is declared
```

`Library::load(path)` loads a `.mtcLib` at run time (its classes become visible to `Class::forName`), with the libraries it needs, which may stand [beside it or with those of the program](../cli/projects.md#running-with-packages), and `Library::unload(name)` unloads it: the classes and interfaces it registered go, with their reflection objects (a class the program or another loaded library has too, such as a copy of `Class` the library bundles, stays), and a `Library` or `Class` kept from before throws `IllegalStateException`; loading the library again makes a new one. The main program cannot be unloaded. A rebuild (`ScriptInterpreter::resetForRebuild`) releases the loaded libraries too.

An object can outlive the library that declared its class. Its methods cannot: they have no code any more, also when another version of the library was loaded since, whose methods belong to another class of the same name.

| On an object of an unloaded library | Result |
|---|---|
| a method its library declares, also when the runtime calls it (`toString`, `equals` and `hashCode` in a string, a `HashMap` or a `for`-each) | `IllegalStateException`: "Cannot call Cell::tag: library 'CellLib', which declared class 'Cell', is no longer loaded" |
| a lambda the library made | `IllegalStateException` |
| `getClass()` | `IllegalStateException` |
| `Method.invoke` and `Field.get` / `Field.set` of the class loaded now | `IllegalArgumentException`: the object is not an instance of it |
| reading and writing fields | works |
| methods inherited from a class that is still loaded, such as `getMessage()` of an exception, and those of `Object` | work |
| `==`, `isClassOf`, casts, `catch` | work, by the names of the types, as for any object |
| `Int`, `Float`, `Bool` and `String` | go on with the class loaded now |

To take state over to a new version, read the fields of the old object and make a new one. A `HashMap` whose own class came with the unloaded library is such an object too; collections the program imports itself stay usable.

## Interface proxies (experimental)

`lib/reflect/Proxy.mt` (MYT-561) makes an object that implements an interface and passes every call to an `InvocationHandler`, as Java's `java.lang.reflect.Proxy` does. mType generates no code at run time, so the proxy class is generated when the script is compiled, for an interface marked `@Proxyable`. It is named `$Proxy$` followed by the interface name: user code cannot write that name and discovery leaves it out, but `getClass()` and `Class::forName` see it.

`Proxy::newProxyInstance(iface, handler)` returns the proxy as an `Object`; cast it to the interface.

**What the handler receives:** the proxy, the interface's `Method` (the same object `getMethod` returns) and the arguments as they were passed. `InvocationHandler` declares them as `Object?[] args`, because a parameter declared with `?` may be `null`. A handler for an interface without such parameters may write `Object[] args`, as below, and reads each argument without a check.

**What the handler returns:**
- a box for a primitive return type (an `Int` for `int`);
- an object for a class or interface type;
- anything for a `void` method (it is ignored).

Returning `null` where the return type is not nullable throws `NullPointerException`. What the handler throws reaches the caller unchanged. A handler that passes the call on with `method.invoke(target, args)` lets the target's exceptions arrive as `InvocationTargetException`.

This first version is experimental. It covers an interface that:
- is declared in the script being compiled (not an imported one);
- is not generic, and has no async or generic methods;
- extends only interfaces declared in the same script.

`toString`, `equals` and `hashCode` are not forwarded. For an interface outside these rules there is no proxy class, and `newProxyInstance` throws `IllegalArgumentException`. A program with a `@Proxyable` interface must import `lib/reflect/Proxy.mt`, in any of its files; without it the compiler says so at the interface.

```mtype fixture=reflect/proxies.mt
import * from "lib/reflect/Proxy.mt";
import * from "lib/primitives/Int.mt";

@Proxyable
interface Calculator {
    function add(int a, int b): int;
    function reset(): void;
}

class Tracing implements InvocationHandler {
    public function invoke(Object proxy, Method method, Object[] args): Object? {
        print("called " + method.getName() + " with " + args.length + " argument(s)");
        if (method.getName() == "add") {
            return new Int((int) args[0] + (int) args[1]);
        }
        return null;                                   // a void method's result is ignored
    }
}

Calculator calc = (Calculator) Proxy::newProxyInstance(Class::forName("Calculator"), new Tracing());
print(calc.add(2, 3));                                 // called add with 2 argument(s), then 5
calc.reset();                                          // called reset with 0 argument(s)
print(calc.getClass().getName());                      // $Proxy$Calculator
```

## The reflection ABI and removed APIs

`lib/reflect` and the engine share a private interface, the `__reflect_*` natives. `Class.mt` checks before the program's main code runs that the engine provides the reflection ABI it was written against (`Class::REFLECT_ABI`); a mismatch stops the program with "lib/reflect expects reflection ABI N, engine provides M; use the mTypeLib release that matches this mType". Use the `lib/reflect` that comes with your mType.

Removed (MYT-555): `getNativeHandle()`, `getDeclaringClassHandle()` and `getClassHandle()` (compare reflection objects with `==`, use `getDeclaringClass()`), `Field.getInt` / `setInt` (use `get` / `set`, with `null` for a static field), and the raw int-handle natives a script could call directly (`__reflect_forName`, `__reflect_getField`, `__reflect_invokeMethod`, `__reflect_invokeStaticMethod`, `__reflect_newInstanceWithArgs` and the others): use `lib/reflect`. The migration table is in `CHANGELOG.md` at the repository root.

## See also

- [Annotations](../language/annotations.md)
- [Exceptions](exceptions.md)
- [Architecture / VM](../architecture/vm.md): class metadata in bytecode.
