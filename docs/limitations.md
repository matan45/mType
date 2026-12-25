# mType 1.0.0 Known Limitations

The 1.0.0 release is a stable-core release. The following advanced gaps are documented follow-up work and do not block the release.

## Language Semantics

- An expression or statement can be at most 800 levels tall (MYT-667): every operator of a chain (`a + b + c`), interpolated part of a string, cast or `?:` counts 1, every call, index or member access of a chain (`x.f().g()`) 2, every nested statement (a block and an `else if` included) 3. That is about 780 operators, 390 chained calls or 260 `else if`. Parentheses, call arguments and array literals nest about 75 deep, and a type can have 255 `[]` and `<...>`. Past a limit the compiler reports MT-E0005 at the place; split the expression with local variables, or use a `switch` (which has no such limit) instead of a long `else if` chain. The compiler and the language server walk the syntax tree recursively, so a taller tree would overflow the native stack of a thread with 1 MB, the default for the threads of an embedding application on Windows.
- A class can have at most 100 ancestors, `Object` included, and an interface at most 100 on its longest path of `extends` (MYT-742): "Inheritance chain exceeds maximum depth of 100 levels".
- Nested classes and nested interfaces are rejected at parse time (`mType/parser/ClassParser.cpp`, `mType/parser/InterfaceParser.cpp`).
- Generic types are invariant on cast: `Container<Dog>` is not assignable to `Container<Animal>` even when `Dog extends Animal`, and a run-time cast between them throws `ClassCastException`. An object created as `new Box<T>()`, or an array created as `new T[n]`, `new Box<T>[n]` or a literal of `T` values, in generic code records the type argument T stands for in that call. A cast in generic code, `(Pair<Num, T>) o` or `(T[]) o`, compares with the type argument T stands for in that call, as `isClassOf` does. A type argument that is not known at run time (the T of a generic method called on an interface without type arguments, or one an object did not record) is passed over; the others are compared. A raw cast, `(Pair) o`, compares only the class.
- A null check does not narrow a variable that a lambda or nested function in the same body assigns (Kotlin's rule), neither inside the lambda nor in the outer code; a global assigned by a named function is never narrowed inside functions. Copy the value to a local first.
- What is known about null follows variables and field paths (`node`, `this.head.next`), not calls and not array elements: copy `items[i]` to a local and check that (MYT-749).
- A lambda captures a variable declared in a loop body (or a for-each variable) per iteration. Reassigning such a variable after a lambda captures it, or inside a lambda, is a compile error; the `for (int i ...)` header variable cannot be captured when the loop changes it.
- A value-class method that assigns `this.x` changes the variable, field or array element it is called on (`p.bump()`, like `p.x = v`). A parameter and a for-each variable are copies of what was passed or iterated, so the call changes that copy. The change is dropped, as it was before MYT-631, when the receiver is not a place the compiler knows to hold a value object:
  - a call result or a `new` expression (`make().bump()`, `list.get(0).bump()`);
  - a variable of an interface type, `Object` or a type parameter that holds a value object (`Bumpable b = counter; b.bump();` leaves `b` as it was);
  - a field read through `?.` (`h?.c?.bump()` leaves `h.c` as it was; check `h` for `null` and write `h.c.bump()`).
  Calling such a method on a `final` local or through a `final` field is a compile error; on a `final` top-level variable it fails at run time ("Cannot assign to final variable").
  What the arguments change in the receiver stays (`c.add(c.next())` adds to the value after `next()`). A change that other code makes to the same variable while the method runs is overwritten when the call returns, and a method that throws leaves the receiver as it was before the call.
- The default `equals` (a class with no `equals` of its own) compares an array field by identity: two objects holding different arrays with the same elements are not equal. Write `equals` and `hashCode` to compare array contents.
- Explicit type arguments of a call bind by position to the method that runs, so an override or an interface implementation may name its type parameters differently (`<A> m(A x)` overrides `<T> m(T x)`, MYT-630, MYT-732); both must declare as many type parameters as the method they implement or override.
- The type arguments of a method call are inferred when the method is called on a class or with `super.` (MYT-752, MYT-753). Called on an interface, a generic method without written type arguments compiles, but its type parameters stay unknown: a `new Box<T>(...)` in it is a `Box` of an unknown argument, for which `isClassOf Box<Int>` is false, and the type of its result is not checked.
- Type arguments of a call are not checked against the bounds of the called function or method: `max<Pear>(a, b)` compiles for `<T extends Comparable<T>> max(T a, T b)` and fails at run time when the missing method is called (MYT-43). Type arguments of types are checked (MYT-731).
- Null and non-null types (MYT-735): `null` does not go into a class, interface, array or lambda type without `?`, and a variable declared without a value (`Apple a;`) must be assigned on every path before it is read. What the compiler does not see gives a `NullPointerException` at the first use:
  - a global that some function or method assigns, or that is read inside one, is not checked for assignment: when that function runs is not known. A lambda that reads a variable is an error only when nothing assigns the variable after it.
  - the fields of a new object start as `null` whatever their type. So do the elements of a new class array (`new Apple[3]`); one that was never set is a `NullPointerException` where it is read (MYT-749), and an `Apple?[]` may hold `null`.
  - an override may leave out the `?` of an array element or of a type argument (`f(Apple[] a)` overrides `f(Apple?[] a)`, MYT-732, MYT-749). It then gets a `NullPointerException` where it reads an element that is `null`.
  - `Map.get` and `Map.put` return `V` and give `null` for a missing key, as in Java. Use `containsKey` or `getOrDefault`.
  - inside a generic class, `null` can be given to an unbounded `T` (MYT-280), so `clear()` can empty a `Box<Apple>`.
- A cast keeps the `?` of its operand: `(Apple) maybe` is an `Apple?` unless `maybe` was checked (`maybe != null`, `maybe isClassOf Apple`). `(Apple?) x` is not a cast the parser takes. Only variables and fields are narrowed, not calls: copy `map.find(k)` to a local variable, check that, and use it.
- A for-each source typed `Object`, or by a type parameter with no Iterable bound, is a compile error (MT-E2007). Bind the source to a typed local, or declare the bound (`T extends Iterable<Int>`). A `toArray()` call or an indexed element whose type the compiler cannot name is iterated at run time as whatever it is, an array or an Iterable, and its elements are not checked against the loop variable at compile time. If it is neither, the loop throws a `ClassCastException`; a class that has an `iterator()` but does not say `implements Iterable` is no Iterable.
- `x.length` reads a field named `length` only when the compiler knows `x` is a class or interface (MYT-627). On a receiver typed `Object` or by a type parameter (bounded or not) it is an array length, and throws a `ClassCastException` ("Cannot get the length of Rope: it is not an array") when `x` holds an object: cast to the class first (`((Rope) x).length`).

## Standard Library

- A collection holds no `null` elements or keys (`IllegalArgumentException`), and a `HashMap` holding a `null` value cannot snapshot its values with `values()` (the list rejects the `null`). `getValues()` still returns them.
- `Stream.collect` does not infer its result type through a `Stream<T>` receiver: write it on the variable (`List<Int> xs = s.collect(Collectors::toList<Int>());`). Group order in `Collectors::groupingBy` / `toMap` follows `HashMap` and is unspecified.

## Reflection

- `getGenericSuperclass()` / `getGenericInterfaces()` (MYT-656) give a supertype that names a type parameter of the type they are asked on as the raw type (the open `Sub<T> extends Base<T>` gives `Base`), where Java gives a parameterized type over the type variable: mType has no `Class` for one. `getSuperclass()` stays raw and `getInterfaces()` does not apply a closed type's arguments; use the generic forms for `Base<String>`.
- `getMethod(name, n)` throws `IllegalArgumentException` when more than one visible signature has `n` parameters; a generic override spelled with the type argument (`Base<T>.f(T)` and `Sub extends Base<Int>`'s `f(Int)`) counts as a second signature there, as it is listed twice by `getMethods()`. Use `getMethod(name, Class[])` (MYT-550).
- `setAccessible(true)` changes the member's one reflection object, so it applies to every holder of that member in the interpreter (MYT-543).
- MYT-555 removed the public int-handle natives (`__reflect_getFieldValue`, `__reflect_invokeMethod`, `__reflect_forName`, ...); the `__reflect_*` natives that remain are the private interface `lib/reflect` calls, and `Class.mt` checks the engine's reflection ABI before main. Field access (static fields included) goes through `Field.get` / `Field.set` with access, final and type checks (MYT-553).

## Runtime and JIT

- JIT specialization is limited to proven hot paths and falls back to interpreter execution for unsupported opcodes. A function that waits with `await`, one with a lambda that assigns its variables, and the body of a lambda run in the interpreter; `try`, `throw` and lambdas that only read are compiled (MYT-754). `--jit-stats` names what was refused.
- The rows of an `int`, `float`, `bool` or `string` array created with all its sizes (`new int[3][3]`) are views, not owning arrays: `arr[i] = newRow` throws an `UnsupportedOperationException`. The rows of `new int[3][]` can be replaced. The single-entry sub-array view cache in `FlatMultiArray` is intentionally narrow.
- A recursion through native callbacks — reflection's `Method.invoke` and `Constructor.newInstance`, a `toString()` run by a string concatenation, a callback run by a plugin — uses the native stack in both tiers and cannot continue in the interpreter. The programs of mType have an 8 MB stack on every platform, which holds about 1700 levels. In an application that embeds mType the stack of its thread counts: about 180 levels fit in 1 MB, fewer when the script's functions between them are compiled. The next one ends the script with "Stack overflow: the native stack is exhausted by nested calls from native code into the script" (MYT-642). Such a call no longer copies the VM's call stack (MYT-643): the process peaks at 24 MB when an 8 MB stack runs out (1.1 GB before). The report shows the innermost calls. A JIT-compiled recursion has no such limit: it continues in the interpreter before the native stack runs out (MYT-637).
- A stack trace has the same lines and places in compiled code as in interpreted code, with two exceptions (MYT-743). A function whose `return` calls the function itself, with only `int`, `float` and `bool` as parameters and result, runs as a loop: its trace has one line for all of these calls. And a runaway recursion gets to another depth before the stack overflow error, so the number of its calls differs. `--no-jit` shows every call.
- Shape-specialized generics have eligibility limits — polymorphic inline-cache entries must all clear the per-entry checks, the combined instruction count must stay within the inline-size budget, and callees that use custom equality / hash dispatch may be excluded.

- On Windows before version 10 1903, the path of a script or project must fit the system's ANSI code page; later versions take any path (MYT-667).

## Language Server

- Range formatting is not implemented. The server advertises full-document formatting only (`documentRangeFormattingProvider: false` in `languageserver/src/MTypeLanguageServer.cpp`); `formatRange()` currently delegates to `formatDocument()`.

## Packaging

- GitHub Releases are the only 1.0.0 distribution channel. Prebuilt archives for Windows, Linux, and macOS are published per tag.
- Marketplace publishing (VS Code), MSI, Homebrew, apt, winget, Chocolatey, and Scoop packages are out of scope for 1.0.0.
