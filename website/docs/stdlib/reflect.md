---
title: Reflection
sidebar_position: 8
---

# Reflection

`lib/reflect/` provides first-class reflection over classes, methods, fields, constructors, and annotations.

## Types

| Type | File | Role |
|---|---|---|
| `Class` | `lib/reflect/Class.mt` | A reflected class declaration. |
| `Method` | `lib/reflect/Method.mt` | A reflected method on a class. |
| `Field` | `lib/reflect/Field.mt` | A reflected field. |
| `Constructor` | `lib/reflect/Constructor.mt` | A reflected constructor. |
| `Annotation` | `lib/reflect/Annotation.mt` | A reflected annotation instance. |
| `Library` | `lib/reflect/Library.mt` | Loaded `.mtcLib` introspection. |
| `Modifier` | `lib/reflect/Modifier.mt` | Access modifier flags. |

## Looking up a Class

```mtype
import * from "lib/reflect/Class.mt";

Class c = Class::forName("Service");
print(c.getName());
```

## Listing Methods

```mtype
import * from "lib/reflect/Class.mt";
import * from "lib/reflect/Method.mt";

Class c = Class::forName("Service");
Method[] methods = c.getDeclaredMethods();
for (Method m : methods) {
    print(m.getName() + " : " + m.getReturnType());
}
```

`getMethods()` and `getFields()` list public members including inherited ones; `getDeclaredMethods()` and `getDeclaredFields()` list the class's own members at every access level. In `getFields()` the class's own fields come first (instance, then static, in declaration order), then each ancestor's; a field name declared closer to the class hides the same name farther up. An override hides the ancestor's method in `getMethods()`.

`getMethod(name, n)` returns the first method with `n` parameters: instance methods along the superclass chain (overloads in declaration order), then static ones. Same-arity overloads are distinct `Method` objects in the listings.

`getDeclaringClassHandle()` on a `Field`, `Method` or `Constructor` is the class that declares the member, also when the member was reached through a subclass. For a member reached through a closed generic type (`Box<Int>`) it is the open class (`Box`).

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

`newInstance` and `invoke` are **instance** methods — call them with `.` on a `Constructor` or `Method` value returned from reflection. Both take a `Object[]` of arguments. An exception thrown by the invoked method or constructor reaches the caller as it was thrown.

## Errors

A failed reflective operation throws a typed exception from `lib/exceptions/` that a script can catch. `lib/reflect` imports these classes, so no import of your own is needed.

| Failure | Exception |
|---|---|
| `Class::forName` of an unknown or malformed name | `ClassNotFoundException` |
| a missing field, or a non-public one through `getField` | `NoSuchFieldException` |
| a missing method or constructor, or a non-public one through `getMethod` / `getConstructor` | `NoSuchMethodException` |
| reading, writing or invoking a private or protected member, or writing a final field, without `setAccessible(true)` | `IllegalAccessException` |
| `newInstance` of an abstract class | `InstantiationException` |
| a bad argument (a negative parameter count, a `null` class name, an annotation parameter that is missing or of another type, a reflection object not created by reflection) | `IllegalArgumentException` |

The first five extend `ReflectiveOperationException`, which extends `RuntimeException`:

```mtype
try {
    Method m = c.getMethod("absent", 0);
} catch (NoSuchMethodException e) {
    print(e.getMessage());   // Method not found: absent
}
```

A script that calls the `__reflect_*` natives directly without loading the exception classes gets the nearest loaded ancestor (`ReflectiveOperationException`, then `RuntimeException`, then `Exception`) with the intended class name in front of the message ("NoSuchFieldException: Field not found: x"), or a runtime error when none is loaded.

## See Also

- [Annotations](../language/annotations.md)
- [Architecture / VM](../architecture/vm.md) — class metadata in bytecode.
