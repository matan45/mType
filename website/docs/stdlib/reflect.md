---
title: Reflection
sidebar_position: 8
---

# Reflection

`lib/reflect/` provides first-class reflection over classes, methods, fields, constructors, and annotations.

## Types

| Type | File | Role |
|---|---|---|
| `Class` | `lib/reflect/Class.mt` | Any type: a class, interface, array, primitive, value class or type parameter. |
| `Method` | `lib/reflect/Class.mt` | A reflected method on a class or interface. |
| `Field` | `lib/reflect/Class.mt` | A reflected field. |
| `Constructor` | `lib/reflect/Class.mt` | A reflected constructor. |
| `Parameter` | `lib/reflect/Class.mt` | A method's or constructor's parameter. |
| `Annotation` | `lib/reflect/Annotation.mt` | A reflected annotation instance. |
| `Library` | `lib/reflect/Library.mt` | Loaded `.mtcLib` introspection. |
| `Modifier` | `lib/reflect/Modifier.mt` | Modifier flags. |

`Field`, `Method`, `Constructor` and `Parameter` live in `Class.mt` (their types name `Class`, and an import cycle is an error); `Field.mt`, `Method.mt`, `Constructor.mt` and `Parameter.mt` import it, so importing any of them works.

## Looking up a Class

```mtype
import * from "lib/reflect/Class.mt";

Class c = Class::forName("Service");
print(c.getName());
```

`forName` accepts every kind of type: `"Service"`, `"Box<Int>"`, `"Drawable"` (an interface), `"Comparable<Int>"`, `"int"`, `"void"`, `"int[]"`, `"Box<Int>[]"`. One `Class` type covers them all; the predicates tell them apart:

| Method | True for |
|---|---|
| `isInterface()` | an interface, open or closed |
| `isArray()` | an array; `getComponentType()` is its element type |
| `isPrimitive()` | `int`, `float`, `bool`, `string`, `void` (not the `lambda` mirror) |
| `isValueClass()` | a `value class` (`Int`, `String`, or your own) |
| `isTypeParameter()` | a type parameter such as `T` of `Box` (from `getTypeParameters()`, or a member type) |
| `isClosed()` | a closed generic (`Box<Int>`), class or interface |

`getBoxedType()` gives `Int` for `int` (and `Float`, `Bool`, `String`); `getUnboxedType()` the way back; they stay different types. `getBounds()` gives a type parameter's bounds (`[Object]` when none is declared; `T extends Comparable<T>` gives the raw `Comparable`). `T` of `Box` and `T` of `List` are different mirrors.

`isAssignableFrom(other)` follows superclasses and interfaces transitively and compares closed generics by their arguments. Arrays are invariant (`Animal[]` does not accept `Dog[]`, as `isClassOf` says), `Object` accepts every array and interface, and a primitive accepts only itself (`int` and `Int` differ). `isInstance(obj)` is `obj isClassOf` the type, value objects included; `null` is never an instance. `newInstance()` calls the public no-argument constructor; an interface, array, primitive or type parameter throws `InstantiationException`.

An interface's `Class` lists its methods: `getDeclaredMethods()` its own, `getMethods()` its own and inherited ones. Each is public and abstract, declared by its interface, and `invoke` runs the receiver's implementation. An interface has no fields, constructors or superclass; `getInterfaces()` gives the interfaces it extends, and `getAnnotations()` the annotations on `@X interface I`.

## getClass()

Every value answers `getClass()` with its runtime `Class`:

| Value | `getClass()` |
|---|---|
| an object or a value object | its class, closed with its type arguments for a generic instance (`new Box<Int>(1)` gives `Box<Int>`) |
| a raw `int`, `float`, `bool` or `string` | its box class: `Int`, `Float`, `Bool`, `String` (a method call on the value dispatches there) |
| an array | its array `Class` (`isArray()`), the same as `Class::forName("int[]")` |
| a lambda | the one `lambda` `Class` (a lambda does not record the interface it implements) |

```mtype
import * from "lib/reflect/Class.mt";

int[] counts = new int[3];
print(counts.getClass().getName());            // int[]
Shape s = new Square(2);
print(s.getClass().getName());                 // Square: the runtime class, whatever the static type
```

The receiver's static type does not matter (an interface, a type parameter, an array, `Object`), `super.getClass()` is the object's runtime class as in Java, and `x?.getClass()` is null when `x` is. `getClass()` is built in: it compiles to one native call, `Object.getClass()` is final (a class cannot declare its own), and it needs `lib/reflect/Class.mt` — without that import the call does not compile, and where the compiler cannot see it (a reflective call, older bytecode) it throws an `UnsupportedOperationException` naming the import.

## Listing Methods

```mtype
import * from "lib/reflect/Class.mt";
import * from "lib/reflect/Method.mt";

Class c = Class::forName("Service");
Method[] methods = c.getDeclaredMethods();
for (Method m : methods) {
    print(m.getName() + " : " + m.getReturnType());   // a Class, printed by name
}
```

`getMethods()` and `getFields()` list public members including inherited ones; `getDeclaredMethods()` and `getDeclaredFields()` list the class's own members at every access level. In `getFields()` the class's own fields come first (instance, then static, in declaration order), then each ancestor's; a field name declared closer to the class hides the same name farther up. An override hides the ancestor's method in `getMethods()`.

`getMethod(name, Class[])` returns the method with exactly these parameter types (`int` and `Int` differ); failing that, one whose parameters these are the erasure of (`Object` for a parameter `T`, `Box` for `Box<Int>`). `getMethod(name, n)` returns the one method with `n` parameters; when more than one visible signature has that many — the class's overloads, inherited methods, `Object`'s `equals(Object)` next to a class's `equals(Point)` — it throws `IllegalArgumentException`: pick one by its types. Same-arity overloads are distinct `Method` objects in the listings. `getDeclaredMethod` and `getConstructor` / `getDeclaredConstructor` follow the same two forms (MYT-550, MYT-551).

```mtype
Class[] types = [Class::forName("Label")];
Method m = c.getMethod("show", types);              // show(Label), not show(int)
print(c.getMethod(m.getName(), m.getParameterTypes()) == m);   // true
```

`getDeclaringClass()` on a `Field`, `Method` or `Constructor` is the class that declares the member, also when the member was reached through a subclass. For a member reached through a closed generic type (`Box<Int>`) it is the open class (`Box`). A constructor looked up through a closed generic type is still its own `Constructor`, which makes that type (see Invocation). (`getDeclaringClassHandle()` is deprecated.)

## Member Types

Member types are `Class` objects; the declared spelling is under `*Name()`:

| `Class` form | String form | Notes |
|---|---|---|
| `Field.getType()` | `getTypeName()` | `isNullable()`: declared `?` |
| `Method.getReturnType()` | `getReturnTypeName()` | `void` is a primitive `Class`; `isReturnNullable()` |
| `Method.getParameterTypes()`, `Constructor.getParameterTypes()` | `getParameterTypeNames()` | |
| `Parameter.getType()` | `getTypeName()` | `isNullable()` |
| `Class.getInterfaces()` | `getInterfaceNames()` | |
| `Class.getTypeParameters()`, `Method.getTypeParameters()` | `getTypeParameterNames()` | `Method.isGeneric()`: declares type parameters |

```mtype
class Holder<T> {
    public T item;
    public Holder<T>? next;
    public int[] counts;
}

Class h = Class::forName("Holder");
Field item = h.getDeclaredField("item");
print(item.getType().isTypeParameter());           // true: Holder's T
print(h.getDeclaredField("next").getType());       // Holder (erased)
print(h.getDeclaredField("next").getTypeName());   // Holder<T>
print(h.getDeclaredField("counts").getType());     // int[]
```

A bare type parameter is its own mirror. A type that mentions one is erased in the `Class` form, as Java's `getReturnType` does: `Holder<T>` gives the raw `Holder`, `T[]` gives the erasure of `T` (its first bound, else `Object`) plus `[]`. Names are canonical: `"Box<Int>"`, `"Map<String,Int>"`, `"int[]"`, `"string"`. `Class.toString()` is `getName()`, so concatenation and `print` show the name.

Modifier bits of a class: `PUBLIC` (1) or `PRIVATE` (2, a `private class`), `FINAL` (16; value classes are final), `ABSTRACT` (32), `VALUE` (256), `INTERFACE` (512). Methods also use `STATIC` (8), `ASYNC` (64) and `SYNTHETIC` (128, the compiler's `equals`/`hashCode`).

A class or interface loaded from a `.mtc` or `.mtcLib` (format version 19) reports the same facts as from source: async and synthetic methods, type parameters with their bounds, visibility, interface annotations.

## Reading Annotations

Only `@Retention(RUNTIME)` annotations survive into runtime metadata.

```mtype
import * from "lib/reflect/Class.mt";
import * from "lib/reflect/Method.mt";
import * from "lib/reflect/Annotation.mt";

Class c = Class::forName("Service");
Method m = c.getDeclaredMethod("ping", 0);
Annotation? t = m.getAnnotation("Timeout");
if (t != null) {
    print(t.getInt("ms"));
}
```

`Annotation` exposes typed getters for scalar and array parameters:

| Method | Returns |
|---|---|
| `getInt(key)` | `int` |
| `getFloat(key)` | `float` |
| `getBool(key)` | `bool` |
| `getString(key)` | `string` |
| `getClass(key)` | reflected `Class` handle |
| `getClassArray(key)` | reflected `Class[]` handles |
| `getClassNames(key)` | `string[]` of class names |
| `getIntArray(key)` | `int[]` |
| `getFloatArray(key)` | `float[]` |
| `getBoolArray(key)` | `bool[]` |
| `getStringArray(key)` | `string[]` |
| `isNull(key)` | `true` when the annotation value is `null` |

```mtype
@Retention(RUNTIME)
annotation Uses {
    Class[] types;
    string[] names;
}

class A { }
class B { }

@Uses(types = [A, B], names = ["left", "right"])
class Target { }

Annotation? uses = Class::forName("Target").getAnnotation("Uses");
if (uses != null) {
    string[] typeNames = uses.getClassNames("types");
    string[] names = uses.getStringArray("names");
    print(typeNames[0] + ":" + names[0]);   // A:left
}
```

## Identity

Each class, field, method, constructor and annotation has exactly one reflection object per interpreter, so `==` compares them:

```mtype
Class a = Class::forName("Box<Int>");
print(a == new Box<Int>(7).getClass());                 // true
print(a == Class::forName("Box< Int >"));               // true: same type
print(a != Class::forName("Box"));                      // true: open and closed differ
print(c.getMethod("greet", 0) == c.getMethod("greet", 0)); // true
```

A member reached through a subclass is the same object as the one reached through the class that declares it. `getNativeHandle()` is deprecated: compare the objects instead.

Script code cannot create a `Field`, `Method`, `Constructor` or `Annotation`: their constructors are private (a compile error), and the reflection natives accept only the object reflection created. `setAccessible(true)` is a bypass of the member's access rules, as in Java; because the member has one reflection object, the flag applies to every holder of that member in the interpreter.

A rebuild of the environment (`ScriptInterpreter::resetForRebuild`) and the unload of a library retire the reflection objects of the classes they replace or remove; using one afterwards fails with "Stale reflection handle".

## Invocation

```mtype
Constructor ctor = c.getConstructor(0);
Object[] args = new Object[0];
Object instance = ctor.newInstance(args);

Method m = c.getDeclaredMethod("greet", 0);
m.invoke(instance, args);
```

`newInstance` and `invoke` are **instance** methods — call them with `.` on a `Constructor` or `Method` value returned from reflection. Both take a `Object[]` of arguments.

`invoke` runs exactly the method its `Method` denotes (MYT-550):

- An instance method dispatches on the receiver's class, so a `Method` of a base class runs a subclass's override, as in Java and C#; a private or final method does not dispatch. A `Method` looked up on an interface runs the receiver's implementation.
- A static method runs with `invoke(null, args)`; a receiver passed anyway is ignored.
- Value-class receivers work (`Int`, `String`, any `value class`); a method that changes `this` changes a copy.
- The arguments are converted as a compiled call converts them: an `int` widens to a `float` parameter, an `int` boxes to an `Int` one and an `Int` unboxes to an `int` one (an `Int` to a `float` parameter: unboxed, then widened), a lambda passes to a functional-interface parameter. `null` passes only to a parameter declared `?`. A parameter declared with a type parameter takes any value of its erasure.
- A null receiver for an instance method, a receiver of another class, a wrong number of arguments or an argument that does not fit throws `IllegalArgumentException` before the method runs.
- An async method returns its `Promise`.

`Constructor.newInstance` runs exactly its constructor, with the same argument checks (MYT-551). A constructor looked up through a closed generic type makes that type and checks its arguments against the type arguments:

```mtype
Constructor ctor = Class::forName("Box<Int>").getConstructor(1);
Object box = ctor.newInstance(args);
print(box.getClass().getName());   // Box<Int>
```

`Class.newInstance()` runs the no-argument constructor, as in Java: a non-public one throws `IllegalAccessException` (unless made accessible on the `Constructor`), a class without one `InstantiationException`. A value class comes back as a value object, as `new` makes it.

An exception thrown by the invoked method or constructor arrives wrapped in an `InvocationTargetException` (MYT-552, as in Java and C#): `getCause()` is the object the target threw, with its own message and stack trace. The wrapper's message is the cause's type and message (`IllegalStateException: bad state`), and its stack trace is the cause's. Errors of the reflective call itself (`IllegalArgumentException`, `NoSuchMethodException`, `IllegalAccessException`, `InstantiationException`) are not wrapped, and an async method's rejected `Promise` carries the original exception.

```mtype
try {
    m.invoke(instance, args);
} catch (InvocationTargetException e) {
    Exception? cause = e.getCause();   // what the method threw
}
```

The target runs in the program that holds it, so reflection works across a `.mtcLib` boundary both ways (a library's code invoking a method of your program, your program constructing or invoking a library's class). `invoke` of `toString`, `equals`, `hashCode` or `getClass` on a class that does not declare it gives `Object`'s answer, as a direct call does.

## Errors

A failed reflective operation throws a typed exception from `lib/exceptions/` that a script can catch. `lib/reflect` imports these classes, so no import of your own is needed.

| Failure | Exception |
|---|---|
| `Class::forName` of an unknown or malformed name | `ClassNotFoundException` |
| a missing field, or a non-public one through `getField` | `NoSuchFieldException` |
| a missing method or constructor, or a non-public one through `getMethod` / `getConstructor` | `NoSuchMethodException` |
| reading, writing or invoking a private or protected member, or writing a final field, without `setAccessible(true)` | `IllegalAccessException` |
| `newInstance` of an abstract class, or `Class.newInstance()` of an interface, array, primitive, type parameter or a class without a no-argument constructor | `InstantiationException` |
| the invoked method or constructor threw (the cause is what it threw) | `InvocationTargetException` |
| a bad argument (a negative parameter count, a `null` class name, an annotation parameter that is missing or of another type, a reflection object not created by reflection), an ambiguous lookup by parameter count, or an `invoke` / `newInstance` whose receiver or arguments do not fit | `IllegalArgumentException` |

All but `IllegalArgumentException` extend `ReflectiveOperationException`, which extends `RuntimeException`:

```mtype
try {
    Method m = c.getMethod("absent", 0);
} catch (NoSuchMethodException e) {
    print(e.getMessage());   // Method not found: absent
}
```

A script that calls the `__reflect_*` natives directly without loading `InvocationTargetException` gets the target's exception unwrapped. One that calls them without loading the exception classes gets the nearest loaded ancestor (`ReflectiveOperationException`, then `RuntimeException`, then `Exception`) with the intended class name in front of the message ("NoSuchFieldException: Field not found: x"), or a runtime error when none is loaded.

## See Also

- [Annotations](../language/annotations.md)
- [Architecture / VM](../architecture/vm.md) — class metadata in bytecode.
