# Changelog

This file summarizes user-visible changes for mType releases.

## Unreleased — null does not reach a non-null class type (MYT-735)

`null` was refused for `Apple a = null;` but still got in by seven ways. Each is a compile error (MT-E2007) now, in a direct run and with `--compile`. The bytecode format is unchanged.

| Area | Before | Now |
|---|---|---|
| Conditional expressions (breaking) | `Apple a = c ? null : new Apple();` compiled | `c ? null : new Apple()` is an `Apple?`: it goes into an `Apple?` only, as a value, argument, result or field, and its members need a null check. Each arm is read under what the condition checked, so `a != null ? a : b` is an `Apple` |
| Variables without a value (breaking) | `Apple a; print(a == null);` read `null` | Reading a class, interface, array or lambda variable before every path has assigned it is an error, as in Java. Primitives, `string` and `Apple?` keep their start values. A global that a function assigns or reads is not checked |
| Fields (breaking) | `Box<Apple> b; b.v = null;` compiled | An error; a `Box<Apple?>` takes it, and so does `this.v = null` in a class with an unbounded `T` |
| Interface arguments (breaking) | `List<Int> xs; xs.add(null)` compiled (an `ArrayList<Int>` refused it) | An error; a `List<Int?>` takes it |
| For-each (breaking) | `for (Apple a : apples)` compiled for an `Iterable<Apple?>` | Declare the variable `Apple? a` |
| Casts (breaking) | `Apple a = (Apple) maybe;` dropped the `?` | `(Apple) maybe` is an `Apple?` unless `maybe` was checked |
| Lambda results (breaking) | `Make m = () -> null;` compiled for a method that returns `Apple`, and so did a block that can end without a `return` | Both are errors; the method has to return `Apple?` |
| `Map.computeIfPresent` (breaking) | `(K key, BiFunction<K, V, V> remap): V?` | `(K key, BiFunction<K, V, V?> remap): V?`: a `null` result removes the key |
| `Map.merge` (breaking) | `(K key, V value, BinaryOperator<V> remap): V` | `(K key, V value, BiFunction<V, V, V?> remap): V?`: a `null` result removes the key and is returned |
| Null checks | `!(a != null)` and `a isClassOf Apple` told the compiler nothing about `a` | They narrow `a`, in `if`, `? :`, loops, `&&` and `\|\|` |
| Nested `?` in a parameter or field type | `BiFunction<K, V, V?>` in a method's signature lost the inner `?`; calling a static method with such a parameter failed ("has no bytecode") | It is kept |
| Language server | | Reports a variable read before it is assigned; the other checks are the compiler's |

What to do when upgrading:

* Add `?` to the variable, parameter, result or type argument that really holds `null`, and check it before use.
* Copy a call's result before checking it: `Apple? a = find(); Apple b = a != null ? a : other;`. `find() != null ? find() : other` is an error, because the second call may give something else.
* `(Int) method.invoke(...)` and other casts of an `Object?` need a null check first.
* A class of your own that implements `Map` needs the new `computeIfPresent` and `merge` signatures. A `BinaryOperator<V>` variable no longer fits `merge`: declare it `BiFunction<V, V, V?>`. A lambda needs no change.

Still possible: `null` in the elements of a class array, in the fields of a new object, and from `Map.get` for a missing key (docs/limitations.md).

Tests: pass, error and `.mtc` fixtures for each of the seven (names start with myt735), and language server tests.

## Unreleased — what to do when upgrading (MYT-661 to MYT-732)

The sections below, up to "a subclass without state", belong together. Before using this version:

* **Recompile** `.mtc` and `.mtcLib` files and rebuild exes: the bytecode format is 21, older files are refused.
* **Rebuild libraries** that bundle another version of a standard library class than the program uses: a class, interface or function has one definition per program.
* **Expect new compile errors** where the program failed at run time, or gave a wrong result, before. The most frequent ones:
  * `null` for a `string`: use `String?`
  * a function or lambda that can end without a `return`
  * a field or method that the receiver's type does not have
  * a constructor, `super` or bare call whose arguments fit no overload, or two equally well
  * a type argument that breaks its bound
  * reading a `Holder<Apple?>` without a null check
  * a static method that hides an instance method, or the reverse
* **Expect new warnings** (MT-W2002) for overrides without `@Override`.
* **Equality:** the default `equals` and `hashCode` count inherited fields, and objects of different classes are never equal.
* **JSON:** `null` and numbers with a fraction are refused for `int` fields.
* **Windows:** version 1903 or later is needed, for UTF-8 paths.

Filed: MYT-736 (language server and `.mtcLib` files), MYT-737 (classes that differ in a body only), MYT-738 (JIT shape limits), MYT-739 (`mType script.mtc`), MYT-740 (repeated bounds), MYT-741 (casts with open type arguments), MYT-742 (very large source), MYT-743 (places of some diagnostics), MYT-744 (lambdas that return a promise), MYT-745 (JIT speed of some call and collection benchmarks).

## Unreleased — JIT in built executables, no primitive in an Object (MYT-733, MYT-734)

| Area | Before | Now | Story |
|---|---|---|---|
| Executables of `--build --exe` | ran in the interpreter, without JIT and inline caches | run with the JIT, as `mType script.mt` does. `MTYPE_NO_JIT=1` in the environment turns it off | MYT-733 |
| A primitive where an `Object` is expected | refused for variables, arguments, returns and fields, but accepted in an array literal (`Object[] a = [1, 2]`), an element store (`a[0] = 5`) and `o.equals(5)` | refused everywhere; only the box class converts: `new Int(5)`. **Behaviour change** | MYT-734 |
| `p.equals(o)` where `P` declares `equals(P)` and `o` is an `Object` or another class | refused: "expects P but got Object" | `Object`'s `equals` takes it, as in Java: `equals(P)` answers when `o` holds a `P`, otherwise the result is false. The same for `Int`, `String` and the other boxes | MYT-734 follow-up |
| Element store into an array of any class | `Dog[] a; a[0] = 5` stored the int | an error. **Behaviour change** | MYT-734 |
| A class or interface with a one-letter name | `I i = 5` compiled: `I` was taken for a type parameter | an error | MYT-734 |
| For-each over an array | the elements were not checked: `for (Dog d : cats)`, `for (string s : ints)` compiled. `for (float f : ints)` held an int, so `f / 4` failed at run time | checked as an assignment; an int element becomes a float, a box its primitive. **Behaviour change** | MYT-734 |

**When upgrading:** rebuild executables. Where the compiler names a primitive and `Object`, wrap the value: `[new Int(1)]`, `o.equals(new Int(5))`. That includes the arguments of reflective calls: `args[0] = new Int(5)` for an `int` or an `Int` parameter alike; an error about a wrong argument then names the box (`expected int, got String`). To go through an array of a parent type, declare the loop variable with that type and cast.

## Unreleased — JSON deserialization, import aliases, host stores, waits below compiled code (MYT-661, MYT-662, MYT-663, MYT-730)

| Area | Before | Now | Story |
|---|---|---|---|
| JSON deserialize: which field | With a field declared in both a class and its parent, or a static hiding an inherited field, the JSON value could be checked against or stored in the wrong one; a field typed by a parent's type parameter was not resolved | The nearest declaration decides, for the slot and for its type; `T` of a generic parent is the type the subclass gave it | MYT-661 |
| JSON deserialize: omitted fields | An omitted `int`, `float`, `bool` or `string` field read `null` (arithmetic on it failed later) | It reads 0, 0.0, false or "" (a nullable or class field reads null). No constructor or field initializer runs, as before | MYT-662 |
| JSON deserialize: null | `null` was stored in `int`, `float`, `bool`, `string` fields and array elements | Error naming the field. Declare the field `Int?`, `String?`, ... to accept null | MYT-662 |
| JSON deserialize: arrays | Elements of `int[]`, `string[]`, ... were not checked | A wrong element is an error naming the field | MYT-662 |
| JSON deserialize: boxed fields | A JSON number, bool or string into an `Int`, `Float`, `Bool`, `String` field was refused or left unboxed | It is boxed | MYT-662 |
| JSON deserialize: static final | Overwritten by the JSON value | Keeps its value | MYT-662 |
| JSON deserialize: other | An abstract class could be instantiated; a collection without "elements" was left half built; value-class targets were not value objects; deserialized cycles were never collected | Error naming the class; an empty collection; value objects; the garbage collector tracks the objects | MYT-662 |
| Imported library classes | A class imported from a library under an alias was registered under the alias only, so discovery listed a name `Class.forName` and `hasClass` did not find | Registered under its own name (and the alias, if a host gives one); unloading the library removes both | MYT-663 |
| Host `setStaticField` | Stored any value unchecked; `setField`/`setStaticField` without a VM too | Same check and conversion as `setField` (int widens to float; a wrong type or null for a primitive is an error) | MYT-730 |
| Import aliases | `import { Boom as Bang }` worked from source only: a .mtc or an exe failed with "Class not found: Bang"; `o isClassOf Bang` was false and `(Bang) o` threw | An alias is replaced by the real name while the file is parsed, so every use works, also from a .mtc, an exe and a library import. Recompile old .mtc files | follow-up F1 of MYT-663 |
| Imported functions under an alias | `import { twice as dbl }`: calling `dbl(4)` was "ambiguous call" | Works, with every overload, also inside classes | follow-up F2 |
| Import alias scope | An alias leaked into every file of the program and into `Class.forName`, `hasClass`, `listFunctions` (from source only) | It is a name of the importing file only. Declaring a class, function or type parameter of the same name, giving one alias to two symbols, or importing one name from two libraries under aliases is an error | follow-up F1 |
| JSON deserialize: array type | An array read from JSON had no element type: `isClassOf int[]` was false, `(int[]) o` failed | It is an `int[]`, `Item[]`, ... like one made in the script | MYT-662 |
| JSON: nested arrays | `int[][]` was written as `null`, silently | Written and read as nested arrays, any depth, rows of any length | MYT-662 |
| JSON deserialize: numbers | `3.7` into an `int` gave 3, a number too large wrapped | Only a whole number in range (`3`, `3.0`) is accepted; else an error naming the field. `1e999` is a parse error | MYT-662 |
| JSON deserialize: generic fields | A field `Box<Item>` failed with "Unknown class 'T'" without `__generics` | The declared type arguments are used | MYT-662 |
| JSON deserialize: `__type` | An object of any class was stored in the field; reading it returned another class's slot | Error naming the field unless the class fits the declared type | MYT-662 |
| Host `setVariable` | Stored any value unchecked | Same check and conversion as `setField`. Recompile old .mtc files: their variables have no type and take any value | MYT-730 |
| Objects shared beyond their scope | An object could be freed while still in use, so a field read silently gave another object's value or crashed: after `Log r = c ? a : b`, a cast, `last = a` to an outer local, field or global, a `return` inside `switch`, and for every global object a host used after `runScript` | The object lives as long as it is used | MYT-730 |
| Host calls after `runCompiledBytecode` | The program was freed after the run; a host call crashed | It stays loaded, as after `runScript` | MYT-730 |
| Import aliases: two for one symbol | `import { A as X, A as Y }` knew only `Y` | Every name in the list works | MYT-663 |
| `?:` in compiled code | `a + (c ? x : y)`, `f(c ? x : y)`, `return c ? x : y` and the like gave a wrong value once the function or loop was compiled (after about 100 calls or 500 iterations); arms of different types could crash | Right in functions, inlined callees and loops. Paths that meet with different operand stacks are detected, counted by `--jit-stats` and fail the test that ran them | - |
| `return null` from a compiled function | A function returning `Int?` whose code otherwise uses only ints returned 0 for `null` once compiled | null | - |
| `(c ? a : b).length` | The length of the wrong array, with and without the JIT | The chosen array's length | - |
| `match`, `await x;`, `new X();`, `super.m();` and unused values as statements | Left a value on the operand stack at every execution, so a hot loop grew it | Nothing is left | - |
| Exceptions below compiled code | An exception skipped the `catch` of a function called from compiled code when a function further down threw it | The nearest `catch` runs | - |
| Exceptions in async functions | Depending on who called the function (a lambda, a host call, compiled code), the exception left the call instead of rejecting the promise | The promise is rejected, always | - |
| `await` of a pending promise in a hot loop | "await can only be used on Promise values", or wrong locals, once the loop was compiled | The loop continues in the interpreter | - |
| Strings over 1024 characters | Read "" when made by `+`, interpolation, a literal, a folded constant, stored in a `string[]`, used as a `String` map key or read from JSON | Any length works | - |
| JSON errors | A parse error, a type mismatch, an unknown class, a cycle or a file error ended the script | A `RuntimeException` the script can catch. A bad `\u` escape is a parse error; a text nested deeper than 1000 levels is an error instead of a crash | - |
| JSON metadata keys | `"__type": 5` failed with "bad variant access" | The error names the key and the field | - |
| JSON deserialize: speed | - | json_deserialize_hot about 5 to 10% faster than before MYT-662 (a class's fields are looked up once per call) | MYT-662 |
| `await` of a pending promise below compiled code | When a function was compiled while its calls returned settled promises and a later call had to wait, its result was silently wrong (the awaited value, or a call done twice) | The right value: the wait happens in place and other work goes on. Functions, methods, interface calls, lambdas, constructors, loops, any depth, rejections included | MYT-694 (part) |
| `await` below a `toString()`, `hashCode()` or comparator that a native calls | Silently wrong text or value, with and without the JIT | Right | MYT-694 (part) |
| `await` that nothing can settle, below native code | Hang or wrong value | `RuntimeException`: "await would never end: nothing is left to run that could settle the promise" | - |
| Async methods called by reflection, a host or a native | After a wait they could go on with the wrong locals or run past their end; a rejection skipped their own `catch` | They go on with their own frames; their `catch` and `finally` run | MYT-716 |
| Type of a call to a builtin native | Unknown to the compiler: `strLength(s) + 1.5` was a run-time error, `string t = strLength(s)` stored an int, `int x = print(3)` compiled | It has the native's return type: the first converts, the other two are compile errors. The language server types and shows the same signatures (also `sqrt`, `substring`, `indexOf`, ...) | - |
| JSON parse: `\uXXXX` | Above 0x7F read as "?" | UTF-8, surrogate pairs included. A lone surrogate is a parse error | - |

Tests: MYT-661/662 in the JSON suite (11 new pass, 7 error fixtures, 2 GC tests); MYT-730 (4) and MYT-663 (1) in the plugin suite; MYT-663 in the library and reflection suites; import aliases in the import suite (3 scripts, each from source and from a .mtc, and 6 error fixtures). Second round: 5 pass and 11 error fixtures in the JSON suite, 4 setVariable tests in the plugin suite, 2 in the escape suite, aliasTwice (source and .mtc) in the import suite, 2 language server tests. Third round: 8 control flow scripts (jitJoin*, jitCallsKeepInnerCatch, unusedValuesInHotLoops), 2 await, 1 array, longStrings (source and .mtc) in the string pool suite, 2 pass (one also from a .mtc) and 1 error script in the JSON suite; the test runner fails a test when the JIT met an inconsistent join. Fourth round: 9 pass and 1 error script in the await suite, 2 library tests (projects wait-lib and wait-consumer, in process and as an exe), 1 pass and 2 error scripts in the type checking suite, 1 pass script in the JSON suite, 2 language server tests.

## Unreleased — null receivers, promises as objects, default equality, hash collections (MYT-717, MYT-724, MYT-725, MYT-726)

| Area | Before | Now | Story |
|---|---|---|---|
| `getClass()` on `null` | ended the program: no `catch` could take the error | throws a `NullPointerException`, as any method call does | MYT-717 |
| A `Promise` where an `Object` is expected | a promise did not convert to `Object`: not as an argument, a field, an array or collection element, a cast or an operand of `isClassOf` | a promise is an object: it converts to `Object`, has `toString` (`[Promise:fulfilled]`), identity `equals` and `hashCode`, and `getClass()`. **Behaviour change:** a forgotten `await` before an `Object` parameter now compiles and passes the promise; it shows as `[Promise:pending]` in `print` and in a concatenation | MYT-724 |
| Promises in reflective calls | `Method.invoke`, `Constructor.newInstance` and `Field.set` refused a promise argument | taken for a `Promise<X>` or an `Object` | MYT-725 |
| Default `equals` / `hashCode` of a class with a parent | ignored inherited fields, so `new Child(1, "a")` equalled `new Child(2, "a")` | every instance field counts: inherited, `private` and redeclared ones too. **Behaviour change** for sets and map keys that relied on the old answer | MYT-726 |
| `equals` / `hashCode` generated for a parent (int fields only) | a subclass the synthesis skips (a string field, generic, abstract) inherited the parent's pair, which ignored its own fields | such a subclass gets a pair that calls `Object`'s defaults. Those are the new native `__defaultEquals` and the existing `__defaultHashCode`: a `.mtc` or `.mtcLib` that uses it needs this version or later | MYT-726 |
| The rule "override BOTH `equals` and `hashCode`" (MT-E4001) | checked against parents in the program only | checked against parents in a loaded `.mtcLib` too. A subclass that adds no field is exempt, as in the program. **Behaviour change:** a subclass of a library class with its own `equals` that adds a field must declare both | MYT-726 |
| `super.m()` | found `m` in the direct parent only; `super.toString()`, `super.equals(x)` and `super.hashCode()` failed when no ancestor wrote them | finds the nearest ancestor that has `m`, and `Object`'s methods | MYT-726 |
| A field a subclass declares again | writes by name went to the subclass's field while reads of a variable came from the declared type's: `this.n = v` in the parent changed the child's `n`, a redeclared `final` field could not be assigned at all, and the two tiers could differ | the static type of the receiver picks the field, for reads, writes, compound assignment and `++`, in both tiers. **Behaviour change** for programs that redeclare a field. Bytecode compiled earlier keeps the old behaviour until it is recompiled | MYT-726 follow-up |
| Private and `final` fields of an array element or a value object | `a[i].secret`, `a[i].id = 2` on a `final` field and top-level stores into private fields went through, in one tier or both | refused in both tiers: MT-E3001 and "Cannot assign to final field". **Behaviour change** for programs that relied on the gap | MYT-717 follow-up |
| Using `null` where the declared type says it cannot be (a field or an array element never assigned) | `a[0].x`, `h.arr.length`, `h.arr[0]`, `for (x : h.list)` and `await h.promise` ended the program; no `catch` could take the error, and some had no location | a `NullPointerException` with a location, in both tiers: "Cannot access field 'x' on null object", "Cannot get the length of a null array", "Cannot access an element of a null array", "Cannot iterate over null", "Cannot await null" | MYT-717 follow-up |
| Generated `equals` between a class and its subclass | `new A(1).equals(new B(1))` was true, the reverse false | false both ways: the runtime class must be the same, as `Object`'s default asks. **Behaviour change** for code that relied on the one direction | MYT-726 follow-up |
| Generated `equals` with a nullable field that only the other object lacks | called the field's `equals` with `null`: an `Int?` field threw | false | MYT-726 follow-up |
| `Method.invoke` of `toString`, `equals`, `hashCode` on a lambda | refused | answers for the lambda | MYT-724 |
| `HashMap<A, V>` / `HashSet<A>` with a key of a subclass of `A` | the entry was dropped without an error when `A` has one to four `int` fields and generated equality | every entry is kept. The native store hands its entries to the map or set at the first such key; order, capacity and iteration stay | MYT-570 |
| Keys of a native-store map or set | `getKeys()`, iteration and `remove` gave copies of class keys | the key objects that were put | MYT-570 |
| Fields of a native-store map read by reflection or the host | empty (`count` 0) | the entries. The map leaves the native store when its fields are read | MYT-570 |
| `HashMap`, `LinkedHashMap`, `HashSet` of class keys read from JSON | `get` / `contains` missed every key; a `null` key was left out silently | built with `put` / `add`, so lookups work; a `null` key is a `RuntimeException` that names the place in the JSON | MYT-570 |
| A write through `T extends <value class>` (`p.x = v`, `p.x++`, `p.bump()`, also in lambdas and through fields of `T`) | changed a copy that was dropped | changes the variable, as with the class itself; `final` and the value's type are checked at compile time | MYT-612 |
| MT-E3001 raised at run time | no location | the line of the access, in both tiers | MYT-719 |
| Private and protected methods called from compiled code | not checked: a hot loop could call another class's private method | refused, as in the interpreter. **Behaviour change** for programs that relied on the gap | MYT-719 |
| Private access in a static method called from compiled code, and in a lambda of an inherited method | an allowed access could fail with MT-E3001 | allowed: the class whose code runs decides | MYT-719 |
| A for-each over an `ArrayList` variable that holds a subclass with its own `iterator()` | indexed the list and skipped that `iterator()` | runs it, in both tiers. Bytecode compiled earlier keeps the old behaviour until it is recompiled | MYT-726 follow-up |
| `HashMap` and `HashSet` of primitives in the debugger | the fields were shown empty, `count` 0 | show the entries | MYT-726 follow-up |

Tests: `forEachOverriddenListIterator` (for-each), "fields of a HashMap and a HashSet show their entries" (debugger), `foreignKeys*`, `foreignKeyInHotLoop`, `nativeStoreKeepsKeyObjects` (collections), `hashCollectionsOfObjects` (JSON), `valueClassBound*` (generics), `location*`, `accessInCompiledCode` (class), `myt717` (reflection), `myt724` / `myt725` (await, lambda, overloading, type checking, reflection, library, language server), `myt726` (class, collections, Lombok, library), `redeclaredField*`, `elementField*`, `valueField*`, `globalPrivate*`, `generatedEqualsSymmetric` (class), `null*` (null safety), `annotated_equality_inherited_state_pass` (Lombok), `primitiveIsNoObjectArgument` (overloading), most pass fixtures also as `.mtc`. The test harness keeps its temporary files in a folder of the process, so suites can run side by side.

## Unreleased — getClass() without an import, inherited bare calls, one definition per name (MYT-718)

| Area | Before | Now | Story |
|---|---|---|---|
| `getClass()` without an import of `lib/reflect` | a compile error: for `x.getClass()` one that named the import with a placeholder path, for `x.getClass().getName()` "Class or interface 'Class' not found" | works. The compiler adds the import of `Class.mt` when the program, or a file it imports, calls `getClass()` with no arguments. It looks for the library in: the library folder of files the program already imports, the project's search paths, its aliases, `MTYPE_LIB`, the `lib` folder beside the executable (the release archives now have one). Both layouts are read (`reflect/Class.mt`, `core/reflect/Class.mt`). A program without such a call is unchanged; the bytecode format is unchanged | MYT-718 |
| No library found | see above | one message for every form of the call: the exact import to write, or the `<SearchPath>` to add when the library is outside the project, or the places that were searched | MYT-718 |
| A class named as one of the library's (`Field`, `Method`, `Exception`, ...) in a program that calls `getClass()`; two copies of the library in one program; a linked `.mtcLib` with such a class | a duplicate-declaration error in a library file, or an error inside `Class.mt` | an error that names both files and says what to rename or import. **Behaviour change:** an import-free `getClass()` brings in the library's class names, so such a class must be renamed; without `getClass()` the names stay free | MYT-718 |
| Programs with more than 1000 top-level statements | the parser stopped after 1000 statements, or at a statement it could not advance past, and the rest silently did not run | every statement runs; a token no statement can start with is a parse error | MYT-718 |
| `import { Nope } from "a.mt"` when another import had already compiled `a.mt` | accepted | "Symbol not found", as for a first import. **Behaviour change:** a selective import of a private name, or of a name `a.mt` only imports itself, was accepted in that position too and is now an error everywhere | MYT-718 |
| `import { Timeout } from "a.mt"` of an annotation | "Symbol not found" | accepted | MYT-718 |
| `<SearchPath>` outside the project folder, direct run | "Import path escapes project root" | used, as `--build` does | MYT-718 |
| `--compile script.mt` below a `.mtproj` | the project file was ignored | its search paths and aliases are used. `--compile` still accepts imports from outside the project folder, as before | MYT-718 |
| Finding a `.mtproj` / `.mtworkspace`, and source globs | one unreadable entry in a folder (a socket, a locked file) ended the search with a warning | the entry is skipped | MYT-718 |
| Language server | `x.getClass().` completed and `Class` was known only with the import | both work without it, also while the line is being typed; the errors above are reported with the compiler's text, the missing-import one has a quick fix, and Organize Imports keeps an import of `Class` that `getClass()` uses | MYT-718 |
| A bare call in an instance method (`m(x)` for `this.m(x)`) of a method inherited from a class, a generic parent included, or of `toString()`, `hashCode()`, `equals(o)`, `getClass()` | "Function 'm' not found"; with a free function of that name and arity, the function was called | the inherited method, typed and checked as `this.m(x)`. **Behaviour change:** it wins over a free function of the same name and arity, as the class's own methods did. In a static method it is still not found, and a parent's private method is not inherited | MYT-718 |
| A bare call of the class's own method in a lambda with parameters | called on the lambda's first argument | called on `this` | MYT-718 |
| A class and an interface with one name in two files | accepted; the name meant one or the other by context | MT-E0003, the duplicate-declaration error, as in one file. **Behaviour change** | MYT-718 |
| `<Alias>` whose target is outside the project | "Import path escapes project root" for a direct run and `--build` | the target is a declared import folder, as a `<SearchPath>` is, for every command. A file built alone with `--build` also resolves a relative alias from the project folder | MYT-718 |
| `@Proxyable` without the import of `lib/reflect/Proxy.mt` | "Class or interface 'Proxy' not found" at a method parameter | an error at the interface with the import to write | MYT-718 |
| A linked `.mtcLib` with a class named as one of the reflection library's, in a program that imports `Class.mt` but does not call `getClass()` | an error inside `Class.mt` | the error that names the class and the library | MYT-718 |
| Embedding: `resetForRebuild`, then another script on the same interpreter | "Duplicate class declaration" for a class of the first script, read from freed memory | the compiler starts fresh and the second script runs | MYT-718 |
| Language server | a bare inherited call had no definition, hover, signature or type; bare calls were not references of the method; the errors above were not reported | all follow the compiler | MYT-718 |
| Own bare calls | `int n = m();` accepted a `string` result, a nullable result needed no check, an `int` result stayed an int in a `float` variable, and a for-each over `items()` was rejected | A bare call of the class's own method has the method's type, as `this.m()` | MYT-718 |
| Program and library types | A class and a linked `.mtcLib`'s interface could share a name, or the reverse, without an error | An error that names the library, at compile time and when the library or the `.mtc` is loaded | MYT-718 |
| Language server duplicates | Two different interfaces of one name in a file and its imports were not reported | Reported like the compiler; an exact repeat is still accepted | MYT-718 |
| Completion | A bare name in a class offered no members | Own, inherited and `Object` members in instance methods and constructors, statics in static methods | MYT-718 |
| Program and library classes or interfaces | A program's class or interface with the name of a linked `.mtcLib`'s was skipped by `--build`; loaded beside the library, its definition was used by the library's code too (missing fields and methods, shared static values) | An error that names the library and both files, at compile time and when the library or the `.mtc` is loaded. The same declaration in both is accepted, as for a standard library class. **Behaviour change:** a library built with another version of a standard library class the program also uses has to be rebuilt | MYT-718 |
| Program and library functions | A library's overload could win over the program's own in the program; a library's call could reach the program's function; only one overload of a library function was known to the program | The program's own function wins if it accepts the arguments, the library's answers otherwise. **Behaviour change** where a library's closer overload was called. Library code calls the libraries' functions | MYT-718 |
| Two libraries with one class or interface name | Different declarations loaded and linked without an error, and the second library's code ran on the first one's class. With the same declaration, unloading the first library took the class, and functions of one name, from the other | Different declarations are an error that names both libraries and files, when linked and when loaded. The same one is shared and stays while a program that has it is loaded | MYT-718 |
| Embedding: a library loaded before the main program | loading the program took the library's slot: its code could not be called ("has no bytecode") or unloaded | both work | MYT-718 |

Tests:
* `ReflectionTestSuite_Myt718.cpp`: 6 fixtures (one also as `.mtc`) and 11 callback tests; two `myt718` fixtures in the import suite.
* `exe/annotation-const` reads its annotation through `getClass()` with no import and no search path; `exe/annotation-const-import` keeps the old form. Acceptance criterion 8 asked for the old program with only its import removed, which cannot work: it called `Class::forName`, which names `Class` and does not trigger the implicit import.
* `class/error/getClassWithoutReflectLib.mt` is an error only where no library is found; it is checked in the new suite.
* Language server: `ImplicitReflectionTestSuite` (12 tests). The MYT-535 test on the 1000-statement stop now expects the parse to reach the end of the file.
* Follow-ups: `ClassTestSuite` 5 `myt718Bare*` fixtures (each also as `.mtc`) and 6 error fixtures; `ReflectionTestSuite` bare `getClass()`, `@Proxyable` and alias tests; 3 error fixtures in the import suite (`myt718SameName/`); `ScriptApiNativeTestSuite_Rebuild.cpp` (4 tests); 11 language-server tests.
* Second round: `ClassTestSuite` `myt718BareOwn*` (1 fixture, also as `.mtc`, and 4 error fixtures); `import/pass/alias/aliasIsNoInheritedMethod.mt`; `LibraryTestSuite_KindClash.cpp` (7 tests); 7 language-server tests.
* Names shared with a library: `LibraryTestSuite_SameName.cpp` (21 tests) and `LibraryTestSuite_SameNameLibraries.cpp` (5 tests), projects `same-name-*` and `twin-loop-lib`. MYT-719's `twin-lib` and `twin-consumer` have their common classes in `src/Twin.mt`.

Filed: see G3.followups.md.



A program that never calls `getClass()` pays only for a flag the parser sets. `print("hello");`, a `.mtproj` beside it, scratch builds of 2cb52c06 (base) and of the MYT-718 branch, same folder, alternating runs, pinned to the P-cores (0xFFFF). No compiler was running; other mType test processes were.

| | base | MYT-718 |
|---|---|---|
| cold process, 60 runs, median ms (two series) | 10.10 / 10.07 | 10.08 / 10.00 |
| `--benchmark`, 15 runs, median ms (two series) | 0.59 / 0.57 | 0.58 / 0.59 |

An executable named `g3.exe` measured 9 ms slower than a byte-identical copy under another name, so compare builds under neutral names.

## Unreleased — classes that extend library classes, unloading, loadLibrary, bytecode format 21 (MYT-719, MYT-729)

| Area | Before | Now | Story |
|---|---|---|---|
| A main-program class that extends a `.mtcLib` class, in a built exe or a `.mtc` that loads the library | the parent was not linked: inherited fields, inherited methods, implicit `super()` and `getSuperclass()` failed ("Field 'count' not found on class ...", "Method ... has no bytecode") | works, also over several levels and several libraries | MYT-719 |
| `@Override` of a library method, a library annotation, `@Throw` of a library exception, in the main program | the exe did not start ("does not override", "Unknown annotation", "Exception class ... does not exist") | works; the checks run when the libraries are loaded | MYT-719 |
| `.mtc` and exe without a library: `@Override` of an interface method or of a parent declared later in the file, `@Throw` of a class declared later | the file did not load (MT-E4001, MT-E2007) although the source ran | loads | MYT-719 |
| A class whose parent no loaded program defines (exe, a library missing) | an error at the first use of an inherited member | an error at start that names the class and the missing parent | MYT-719 |
| `unloadLibrary` while a main-program class extends one of the library's classes (behaviour change) | unloaded; the subclass lost its parent | refused, with the names of both classes | MYT-719 |
| JIT tier: a store to a field that the loaded library no longer has | silently accepted | the "Field ... not found" error of the interpreter | MYT-719 |
| JIT tier: a hot call between the main program and a library | could read the wrong program's code and constants (a wrong name, "invalid vector subscript", a crash) | runs the called method | MYT-719 |
| JIT tier: a program and its libraries (or two versions of a library) with a function, a loop or a field access at the same place | compiled code, OSR loops and inline caches were shared by name or offset: wrong results without an error | each belongs to its program | MYT-719 |
| JIT tier: a hot function that calls a static or free function of a library | "JIT: cannot call function ..." | calls it | MYT-719 |
| `unloadLibrary`, a rebuild, a replaced main program | code compiled for the old program could still run; a library loaded again kept uninitialized static fields | all compiled code is dropped and hot code compiles again; static fields are initialized again (from a host, with `runStaticInitializersForLoadedPrograms`) | MYT-719 |
| `unloadLibrary` called from code the library is running (behaviour change) | unloaded, then ran freed code | refused: "its code is running" | MYT-719 |
| A `.mtc` that loads its library with `loadLibrary` and uses the library's annotations, exceptions in `@Throw`, or interfaces | did not load: "Unknown annotation" | loads; those classes are checked when the library is loaded | MYT-719 |
| `mType --build` (one `.mtc` per source) of a project with library packages | the packages were ignored: "Parent class ... does not exist" | the packages are linked, as with `--exe` | MYT-719 |
| A call of a native such as `print` outside a class, in a project that links a `.mtcLib` | "no matching overload for call to 'print'" when the library had been built by the command line | compiles | MYT-719 |
| `.mtc` / `.mtcLib` format (behaviour change) | version 20 | version 21: five unused array opcodes are gone and later opcodes are renumbered; recompile `.mtc` and `.mtcLib` files and rebuild exes | MYT-729 |
| Reading an element of a value that is not an array | "ARRAY_GET_ALIAS: Invalid array type" when the element was stored into a local | "ARRAY_GET: Invalid array type" everywhere | MYT-729 |
| `unloadLibrary` while an async call into the library waits | unloaded; the call went on in another program's code | refused: "Cannot unload library 'X': an async call into its code has not finished"; it unloads once the call is over or nothing can finish it | MYT-719 |
| `unloadLibrary` while a running server has a callback of the library | unloaded | refused: "a server still has a callback of it (stop the server first)" | MYT-719 |
| `unloadLibrary` of a library loaded before one whose async call waits | the call went on in the wrong library | the call goes on where it was | MYT-719 |
| Calling a lambda of an unloaded library | ran the caller's code at the lambda's offset | "Cannot call this lambda: the program or library that created it is no longer loaded" | MYT-719 |
| A program that awaits an async function of a library which really waits | "Invalid binary operation" or other wrong behaviour | works | MYT-719 |
| An async method started by `Method.invoke` or a native, resumed from another call depth | crash, or "Local variable slot out of bounds" | works | MYT-719 |
| `try { await p } catch` in such a method, when `p` is rejected | the `catch` was skipped | the `catch` runs | MYT-719 |
| An object created at the top level of a script, used after a top-level `await` | could hold another object's values, or crash | keeps its values | MYT-719 |
| `loadLibrary` (`Library.load`) in a script or an exe | the library's static initializers did not run: its static fields were null | they run before the call returns, once per load, dependencies first; a class the program has too keeps its state | MYT-719 |
| A static initializer that fails in `loadLibrary` | did not run | `loadLibrary` throws a `RuntimeException` that names the library, the exception and the place; nothing the call loaded stays, and the library can be loaded again | MYT-719 |
| Any error of `loadLibrary` and `unloadLibrary` (missing file, name clash, refused unload) (behaviour change) | ended the program, also inside `try` | a `RuntimeException` the script can catch | MYT-719 |
| `loadLibrary` when a second library of the call is refused | the dependencies loaded before it stayed | nothing of the call stays | MYT-719 |
| A program compiled against a `.mtcLib` that declares or imports a class the library has too (`Exception`, for example) | the class came from the library only: "Class not found" before the library is loaded and after it is unloaded | the program has its own record of the class | MYT-719 |
| The stack trace of an engine error that passed through a library | names and lines of the library's frames looked up in the main program | each frame's own program | MYT-719 |
| A static initializer that awaits a pending promise, in an exe or a library | "no event loop is available", or later wrong behaviour | it waits, and `loadLibrary` returns when the library is ready; a promise nothing can settle is the "await would never end" error, with the library's name and the place | MYT-719 |
| `loadLibrary` or `unloadLibrary` from another task while a library's initializer waits | not possible before | loading that library, or one that depends on it, is an error ("library 'X' is not ready: another task loads it ..."); unloading it is refused; other libraries load and unload as usual | MYT-719 |

Tests: library suite `LibraryTestSuite_MainExtendsLib` (13 cases in process, an exe, a missing library, a changed library, unload, `--build`), three `.mtc` round trips in the annotation suite (MYT-719); array creation operands, element into a local as source and `.mtc`, version 20 rejected (MYT-729).
Follow-ups 1 and 3: `LibraryTestSuite_SharedPrograms` (15 cases, projects `twin-lib` and `twin-consumer`), three cases "Library loaded by a complete program".

Suspended calls: `LibraryTestSuite_AsyncUnload` (11 cases), three `await/pass/myt719*` fixtures.

Initializers of loaded libraries: `LibraryTestSuite_LoadInitializers` (27 cases, most as exe and as `.mtc`).

## Unreleased — strings and null, overloads, Object methods on every receiver, checks at compile time (MYT-720, MYT-721, MYT-722, MYT-723)

| Area | Before | Now | Story |
|---|---|---|---|
| Static fields | A method call on a primitive static field (`Holder::name.length()`), or on a bare own or inherited primitive field, was refused: "Class or interface 'string' not found" | It works as on a local; a bare static field of the class is typed and its calls are checked | MYT-722 |
| Null and primitives (breaking) | A literal `null` could be stored in a `string`; other primitives said "cannot assign object to int" and advised the unspellable `int?` | `string` is as non-nullable as `int`: storing, passing or returning `null` (also through a ternary) is a compile error that names the box type (`String?`, `Int?`) | MYT-720 |
| Default values | An uninitialized primitive local or global held null (`int n; n = n + 1` failed) | It starts as `0`, `0.0`, `false` or `""`, like a field or an array element | MYT-720 |
| Constructor overloads (breaking) | `new` checked the first constructor that accepted the arguments and the VM chose again by value tags, so `new C(new B())` could run `C(A)` | The most specific constructor for the static argument types runs, as for methods; no fit or a tie is a compile error | MYT-721 |
| `super(...)`, `this(...)`, `super.m(...)`, bare `m(...)` (breaking) | Arguments were not checked and overloads were chosen by count | Checked and resolved like `new` and `this.m(...)` | MYT-721 |
| Box arguments | A box for a primitive parameter was refused by functions, constructors and overloaded methods | Unboxed at the call; an overload that needs it ranks after subclass conversions | MYT-721 |
| Overloaded functions called inside a class | The last declared overload ran, unchecked | Resolved as outside a class | MYT-721 |
| Overloaded functions | A call had the return type of the last declared overload (`int n = twice(4)` failed); `f()` ran `f(string)` when that was declared later | The call has the type of the overload that runs, and `f()` runs the overload without parameters | MYT-721 |
| Libraries | After importing a `.mtcLib`, `print("x")` could report "no matching overload"; a library constructor with a nullable class parameter could not be matched | Natives are not re-imported; loaded constructor signatures match the source ones | MYT-721 |
| Object's methods | `toString()`, `equals()`, `hashCode()` were refused on interface-typed and array-typed receivers | Callable, typed and checked as on an `Object`; completion, hover and signature help list them | MYT-723 |
| Lambdas as objects | `Object o = task; o.toString()` ran the lambda's body | Object's methods answer for the lambda itself; an interface's own `toString()` still runs the body | MYT-723 |
| Argument count | `o.equals()` on an `Object` receiver compiled | Compile error | MYT-723 |
| Static fields | `static S inst = new S()` in class S was reported as "Circular static field initialization" | A singleton field compiles; cycles between classes and instance-field cycles are still errors | follow-up |
| Unknown methods | On a class with a one-letter name, and through `super`, an unknown method failed only when it ran | Compile error, as for any receiver | follow-up |
| Object's methods | `new Pet().equals()`, `t.equals()` on a type parameter and `super.equals()` compiled | The argument count is checked on every receiver | follow-up |
| Generic functions | The result of `function <Elem> pick(Elem a): Elem` was taken for a class `Elem` when the program had one | It has the type of the argument, or is unknown | follow-up |
| Functional interfaces | An interface that redeclares `equals(Object)`, `hashCode()` or `toString()` next to its own method refused a lambda | It accepts one; those methods answer for the lambda | follow-up |
| `print` | A lambda or an array printed an empty line | Prints what string concatenation gives (`<object>`, `[1, 2]`) | follow-up |
| Casts (breaking) | `(string) null` gave the text "null" | "Cannot cast null to string", as for the other primitives | follow-up |
| Language server tests | Two test processes started together shared temp directories and could crash | Each directory is claimed by one process | follow-up |
| Casts to a wrapper | `(String) null` gave the text "null"; `(Int) null`, `(Float) null` and `(Bool) null` failed | `null`, as for any class, in both tiers and from `.mtc` | follow-up |
| Unknown methods (breaking) | `count.nope()` on a primitive, or `t.nope()` on a type parameter, failed only when it ran | Compile error; a type parameter is checked against its bounds, or Object | follow-up |
| Missing return (breaking) | A function or block lambda that reached its end without a `return` gave null | Compile error, as for methods; an endless loop and a `match` whose arms all return count as an end, now in methods too | follow-up |
| Signs after `+` and `-` | `a - -1` did not parse, and `a + ++b` ran as `a++ + b` | The sign or `++` belongs to the operand | follow-up |
| Wrapper methods on primitives (breaking) | The result of `5.compareTo(...)` and the like had no known type, so a wrong use was not reported | It has its declared type | follow-up |
| Overloads | An argument matched a parent class or an interface its own class names; the interface of a parent class, the parent of an interface, an interface value and generic supertypes gave "no matching overload" | Any supertype matches, the nearest wins, `Object` is last | follow-up |
| Overloads | `f(Int? n)` did not take a primitive when the method was overloaded | The argument is boxed | follow-up |
| Compiled code | A hot `f()` that called its overload `f(int)` called itself and never ended | Calls the overload | follow-up |
| Compiled code | `"a" + null` gave "a<object>" in a hot function | "anull" | follow-up |
| Null | A field access behind a cast of null (`((Pet) maybe).name`) was an internal error a `catch` did not take | A NullPointerException | follow-up |
| Memory | Releasing a linked chain of many thousand objects could overflow the native stack | It is released without deep recursion | follow-up |
| Generated `equals` | Given a value object, an array or a lambda, it could crash | It is false | follow-up |
| Unknown fields (breaking) | `p.nope` compiled and failed when it ran, or read null from an array element | Compile error for a read, a write and `++`, through `super`, `Class::`, an interface, a type parameter or a primitive; the language server reports it too | follow-up |
| Lambda results (breaking) | A lambda returning a `String` for a `string` was refused in a declaration and gave an object in an argument; a result for a bound type parameter was not checked | Checked, boxed, unboxed and widened like a method's return value; `null` is refused only for a primitive | follow-up |
| `@Override` | The warning for a missing `@Override` (MT-W2002) was never given for most methods, `this` counted as a parameter; `@Override` on a generic method with other type parameter names was refused | Both compare the declared parameters; a warning is given once; the standard library is annotated | follow-up |
| Overloads | A program function given a value of a library's class lost to the library's function of the same name | The program's own function wins, a supertype parameter included | follow-up |

Tests: pass, error, hot-loop (JIT/OSR), `.mtc` and `.mtcLib` fixtures for each story (names start with myt720 to myt723), plus language server tests for Object's methods on interface and array receivers.

## Unreleased — nullable type arguments, Lombok on generic classes, bounds, overrides (MYT-727, MYT-728, MYT-731, MYT-732)

| Area | Before | Now | Story |
|---|---|---|---|
| Override check, type arguments (behaviour change) | A parent parameter with type arguments matched anything: `take(Bag<Pear>)` was accepted over `take(Bag<Apple>)`, and one matching `T` excused the other parameters. Methods of a grandparent were not compared. | Every parameter is compared after the parent's type parameters are bound, against every ancestor. A mismatch is "Method parameter type invariance violation" (MT-E4001). `toString`/`equals`/`hashCode` may still be overloaded. | MYT-732 |
| Override check, `final` and access (behaviour change) | Not applied when the parent's parameter named a type parameter: a `final take(Bag<T>)` could be overridden and a public `take(T)` made private. | Applied to every override. | MYT-732 |
| Override check, return type (behaviour change) | Only the kind was compared: `Pear make()` over `Apple make()` compiled, and so did `Apple?` over `Apple`. | The return type must be the same or a subtype (also inside a `Promise`), and nullable only if the parent's is. | MYT-732 |
| Dispatch of generic overrides (behaviour change) | A call ran the parent's method when a parameter had two type arguments (`Two<T, T>`), when the override wrote a nested `?`, or when a generic method renamed its type parameters. Overriding `<T> own(Bag<T>)` made calls ambiguous. | The override runs. `<A> m(A x)` overrides `<T> m(T x)`. | MYT-732 |
| Nullable type arguments, reading (behaviour change) | `Holder<Apple?> h; h.get().grams` compiled and failed on null at run time (MT-E5005); also fields, inherited, bare and `super` members, `await` of a `Promise<Apple?>`, and storing the result as `Apple`. | Compile error MT-E2007 until a null check. | MYT-727 |
| Nullable type arguments, writing | `new Holder<Apple?>(null)`, `h.set(null)`, `new Holder<Int?>(5)`, `new Holder<Apple?>[1]` and `return null` in an async `Promise<Apple?>` function were refused. | Accepted. | MYT-727 |
| Lombok on generic classes | Every Lombok annotation on a generic class was silently ignored. | Accessors, constructors, `@Builder`, `@ToString` and equality are generated with the class's type parameters: `Pair<A, B>::builder()`, `getFirst(): A`. | MYT-728 |
| `@Data` / `@EqualsAndHashCode` on a generic child (behaviour change) | Ignored. | Counts as a request, so a child of a class that declares `equals`/`hashCode` must declare both itself (MT-E4001), as a non-generic child must. | MYT-728 |
| Lombok constructors and builders, nullable fields | The generated constructor parameter lost the field's `?` and refused null. | `?` is kept. | MYT-728 |
| Constructor with a nullable parameter run from `.mtc` | The constructor was not found in a cached or compiled program. | Works. | MYT-728 |
| Null for an `X[]?` constructor parameter | Refused. | Accepted. | MYT-728 |
| Bounds of type parameters (behaviour change) | `class Sink<T extends Named>` accepted any `Sink<Pear>`; the program failed when the missing method was called, or never. | Every written type is checked: `extends`/`implements`, `new`, casts, member, parameter, return and variable types. Compile error MT-E2007 "Type argument 'Pear' of 'Sink<Pear>' does not satisfy 'T extends Named'". Type arguments of calls stay with MYT-43. | MYT-731 |
| Editor diagnostics | No bound errors; a nested `?` (`Sink<Bag<Apple?>>`) made an implemented method look missing. | Bound violations are reported while typing; the nested `?` is ignored as in the compiler. | MYT-731, MYT-727 |
| Nullable type arguments at a call | `id<Apple?>(null)` did not parse. | Parses, and the parameter and result are nullable. | Generics |
| Bounds, unknown name (behaviour change) | `class Box<T extends Nmaed>` compiled and the bound was never checked. | Compile error "Class or interface 'Nmaed' not found. Did you forget to import it?" (MT-E2007); MT-E1003 in the editor. | Generics |
| Arguments of a method whose class is declared below the call (behaviour change) | Not checked: null and any object were accepted. A Lombok builder is always such a class, so `builder().name(null)` stored null in a non-null field. | Checked like any other call. | Type checking |
| Lombok on abstract classes | Every annotation was silently ignored. | Getters, setters, `toString`, equality and constructors are generated. `@Builder` is an error (MT-E2007): it could not create the object. | Lombok |
| `isClassOf` over a type parameter (behaviour change) | `x isClassOf Pair<A>` in generic code was false for the same instantiation, also in `match`. | `A` is read from the running call. Where it is unknown the type does not equal a known one. | Generics |
| Static and instance methods (behaviour change) | A static method could hide an inherited instance method with the same parameters, and the reverse. | Compile error MT-E4001, also for `static toString()`. | Classes |
| Interface methods declared again (behaviour change) | `interface Bad extends Source<Apple>` could declare `put(Pear)` or another return type. | Compile error MT-E2007: the types must be the inherited ones; a parameter may also take null, a result may become non-null. | Interfaces |
| Lambdas in generic functions and methods | A lambda lost the type arguments of the call that made it: `o isClassOf A` threw "Type parameter 'A' is not bound", `Pair<A>` was false, and inside another generic function that function's `A` was used. | The lambda keeps them: nested, async, stored in a field, run after the function returned, and from `.mtc`. | Generics |
| Async lambda in a function that is not async | `await` in the lambda was refused. | Accepted. | Async |
| Inherited generic methods | A method inherited from `Base<T>` read `T` by name from the child, so `class Pair<A, T> extends Base<A>` tested the wrong type. | `T` is what the child passes to its parent. | Generics |
| A value of type `T` | Could not be assigned to `Object` or to a bound of `T`. | Can be. | Generics |
| Generated equality, nullable `Int?`/`String?` fields | Failed when the other object's field was null. | Compared. | Lombok |
| Generated equality with a value object, array or lambda | Crashed the program. | `false`. | Classes |
| `super.m()` | Not found when the direct parent only inherits `m`. | Runs the grandparent's method. | Classes |
| `equals(Point other)` called through `Object` or a type parameter (behaviour change) | Ran for any argument and read its fields as a `Point`'s, so a `HashMap` could take an unrelated key for equal. | Runs for a `Point`; `Object`'s `equals` answers for anything else. | Classes |
| Compiled code, null fields and string arguments | A null stored by compiled code compared unequal to null; a `string` argument read through a field differed from the interpreter. | Same as the interpreter. | JIT |
| `equals(T other)` in a generic class (behaviour change) | Called through `Object` it ran for any argument, also from `super.equals(other)`. | Runs only for what the receiver binds `T` to (or the bound of `T`); `Object`'s `equals` answers for anything else. | Generics |
| `new T[n]` in generic code (behaviour change) | The array recorded the name `T`: `o isClassOf Apple[]` was false, and `new Box<T>[n]` passed a cast to any `Box<...>[]`. | The array records what `T` stands for in the running call. | Generics |
| Arrays of a parameterized type | Storing an object of a subclass or implementing class in a `Box<Apple>[]` was refused; `Pair<A, B>[]` could differ from itself by spacing. | Accepted; compared without spacing. | Generics |
| Generated equality in a hot loop | Once compiled, `equals` of an `@Data` or `@EqualsAndHashCode` class could throw ClassCastException for an object of another class, or miss an equal one: compiled code misread the bool a native call returned. | Same as the interpreter. | JIT |
| Array literals of `T` values (behaviour change) | `T[] a = [t]` and `[t]` in generic code made an `Object[]`: `isClassOf Apple[]` was false. | The array records what `T` stands for in the running call, as `new T[n]` does; like any `Apple[]`, it is then not an `Object[]` to `isClassOf` and casts. | Generics |
| Generic classes with a one-letter name | `H<Int> h = new H<Int>(1)` did not parse as a local, field, parameter, result, loop variable or cast, in the editor too. | Parses, and its type arguments are checked as those of other classes. | Generics |
| Raw one-letter generic class (behaviour change) | `H h = ...` was accepted for a generic `H`. | Compile error MT-E2007 "Generic type 'H' requires type arguments", as for other names. | Generics |
| Generated equality on `string`, `float`, `bool` fields | `equals` or `hashCode` threw "class not found" unless the program imported the box class. | No import needed; hashes are unchanged. | Lombok |
| Functions named like natives | A function `indexOf(string)` made an imported `String.mt` fail to compile, and `substring(string, int, int)` ran inside `String.substring`. | The program's files call the program's function; the standard library keeps calling the native. | Imports |

Tests: pass and error fixtures for each story in `generics` and `lombok`, run in both tiers (the `.mtc` round trip too where metadata matters), library consumers against a `.mtcLib`, and LSP tests for bounds, nested `?` and Lombok members of generic classes. `lombok/error/generic_class_skip_error` became `lombok/pass/generic_getter_pass`. Three bound error fixtures failed for an unrelated reason (wrong import path, method name case, a non-public member); they are repaired, and with `constraintViolationWrongClass` they now pin the bound message. For the later rows: pass and error fixtures in `generics`, `lombok`, `typeChecking`, `class` and `interface`, and LSP tests for unknown bounds. `lombok/error/abstract_class_skip_error` became `lombok/pass/abstract_class_getter_pass`.

Also: fixtures for each row above in both tiers, with `.mtc` round trips for the generic ones. More than 5,000 random generic programs were run with the JIT, without it, and from `.mtc` in both.

Last rows: `generics/pass/arrayLiteralOfTypeParameter`, `generics/pass/oneLetterGenericClass`, `generics/error/oneLetterClass*`, `lombok/pass/primitiveFieldsWithoutImports` and `import/pass/ownFunctionNamedLikeNative`, in both tiers and with `.mtc` round trips for the pass fixtures; an LSP test for the one-letter class.

## Unreleased — language server protocol, deep and long source, circular imports, UTF-8 paths (MYT-667, MYT-668)

| Area | Before | Now | Story |
|---|---|---|---|
| Language server: replies | A request with malformed params got no reply in most handlers, so the editor waited for it; reading a missing param was undefined behaviour | Every request gets one reply: `-32602` for malformed params, `-32603` for a failure in the server (also shown as `window/logMessage`), `-32601` for an unknown method | MYT-667 |
| Language server: input | `Content-Length: 0`, a lower-case header name or a bad length ended the server or lost the next messages; malformed JSON was dropped silently | Header names are case-insensitive; a bad frame or bad JSON answers `-32700` with a null id and the next message is read | MYT-667 |
| Language server: lifecycle | Requests before `initialize` and after `shutdown` were served; the exit code was always 0 | They answer `-32002` and `-32600`; the exit code is 1 without a `shutdown` | MYT-667 |
| Language server: edits | Of several changes in one `didChange`, the first was kept | The last full text wins | MYT-667 |
| Language server: code lenses | Lens URIs were percent-decoded (and `+` became a space), so the peek view opened a wrong path for names with `#`, `%` or `+` | URIs go out as the client spelled them | MYT-667 |
| VS Code | A failed request could raise the output panel | Failures are written to the "mType Language Server" output channel without opening it | MYT-667 |
| Parser | About 78 nested parentheses or calls, 600 nested `if`s or 1000 `else if`s killed the process (and the language server) with a native stack overflow | MT-E0005 "Parser recursion depth exceeded maximum of 1024", with a source position | MYT-667 |
| Language server: paths | On Windows a workspace folder or file with a non-ASCII name was not indexed, and importing it was reported as "cannot find module" | Such files are indexed, resolved and completed like any other; file URIs percent-encode non-ASCII characters | MYT-667 |
| Parser | A chain of more than about 255 operators was rejected by the optimizer without a source position; elsewhere (a `return`, a condition, an argument) and in long call chains it killed the compiler from about 650 calls or 1170 operators, and the language server from about 3200 | About 780 operators or 390 chained calls compile. Past the limit MT-E0005 "Code is chained or nested too deeply" names the operator, call or statement. A type takes at most 255 `[]` and `<...>` (thousands used to overflow the stack) | MYT-667 |
| Language server: exit | Exiting while a reindex (up to 250 ms after typing) or the workspace scan still ran could crash the process instead of returning its exit code | The server cancels that work and waits for it before it exits | MYT-667 |
| Compile time | The time to compile an operator chain grew with the square of its length: 760 boxed `Int` operands took 3.1 s, 760 `int` ones 0.9 s | It grows linearly: about 0.1 s for both | MYT-667 |
| Paths on Windows | A script, project or `mt_modules` folder whose path has characters outside the ANSI code page was not found by `mType`, `mtpm`, a built executable or (packages) the language server | All executables use UTF-8 paths (Windows 10 1903 and later) | MYT-667 |
| Language server: threads | The workspace index parsed on threads with the platform's stack: 512 KB on macOS, too little for the deepest source the parser accepts | They have 8 MB on every platform | MYT-667 |
| Circular imports | Running a script reported `Circular import detected: ./b.mt`; `--compile`, `--build`, `--build --lib` and `--deps` (also `--deps --cycles`) died with a native stack overflow, and the language server said nothing | Every command that compiles reports that error as MT-E7001 at the import that closes the circle, the language server shows it at the import that leads there and links to the closing one, and `--deps --cycles` lists the circle, also for a file that imports itself | MYT-667 |
| Compile time | It doubled with every layer of files that import the same two files: 22 such layers (44 small files) took 50 s | A file is looked at once however many imports reach it: under half a second | MYT-667 |
| Compiled files | A `.mtc` listed an interface once for every path of imports to it (43 MB for a chain of 800 small files) | It lists each interface once (1 MB) | MYT-667 |
| `--deps` | The tree and `--why` printed nothing for files that only import each other | The tree starts at one file of each such circle | MYT-667 |

Tests: language server suites `protocol` (scripted JSON-RPC sessions through the real message loop) and `messagereader` (MYT-668, MYT-667); five `parserDepth*` fixtures, `longChains` and five more limit and location fixtures in ControlFlowTestSuite (MYT-667); seven protocol tests with non-ASCII folder and file names, two that no background work outlives the server; `chainOperandTypes` and a compile-time check of long chains in ControlFlowTestSuite; four `Exe` tests and a protocol test under a non-ASCII path; language server suite `stacksizedthread`; six `Exe` tests, two `deps` tests and seven `importresolver` tests for circular imports and diamonds; nine Import tests and one `importresolver` test for layers of diamonds and errors in a file two imports reach; two more `deps` tests; the `mtfilewalker` tests no longer depend on the TEMP path; the completion latency tests measure in parses of the document, not milliseconds.

## Unreleased — a subclass without state inherits its parent's equality

MYT-498 (a generic parent is found) and MYT-652 (synthesis sees imported classes) together rejected every subclass of the collection bases: `class IntList extends ArrayList<Int>` with no field of its own failed with "'IntList' must override BOTH explicitly". A class that adds no instance field and declares neither `equals` nor `hashCode` now inherits the pair. A subclass that adds a field, or declares only one of the two, still has to declare both (MYT-274).

Tests: `ClassTestSuite` `subclassInheritsDeclaredEquality`; the two MYT-274 error fixtures failed on a parse error before they reached the rule, and now pin its message.

## Unreleased — object arrays start null, host field access follows the script's rules, `?` in inheritance clauses (MYT-655, MYT-658, MYT-499)

| Area | Before | Now | Story |
|---|---|---|---|
| Object arrays of 16 or more elements | `new Animal[16][0]` was an object with default fields in the interpreter and `null` in JIT code, so a function changed its answer once it was compiled; storing one element made the others non-null, and changes to an object read back from the array could be lost | one storage for every size, the same in both tiers: fresh elements are `null`, and an element is the object that was stored. **Behaviour change:** code that read a field of a fresh element of a large array without storing one first now fails on `null`, as it always did with the JIT and for smaller arrays | MYT-655 |
| `ScriptAPI::getField` / `setField` and `VirtualMachine::getField` / `setField` | the get returned the class's default value, not the object's; the set checked no types | the object's own value; a set converts as `Field.set` does (widening, boxing) and refuses what it refuses | MYT-658 |
| Plugin `objGet` / `objSet` | `objSet` overwrote final fields, stored values of any type and created unknown fields | the same rules as above. A refused store returns `MT_ERR_TYPE`, keeps the old value and leaves a pending error that reaches the script; `objGet` of an unknown field gives null and a pending error. **Behaviour change:** a plugin that ignored the status of such a store now raises. The plugin ABI version is unchanged (2); an array from `makeArray` carries its element type | MYT-658 |
| `?` in an `extends` / `implements` argument | dropped: `class S implements Source<Apple?>` could not declare `function last(): Apple?` | `T` is `Apple?`: parameters must accept null, results may be null, and a caller of `Source<Apple?>.last()` needs a null check. **Behaviour change:** a class that takes a non-null `Apple` for `Sink<Apple?>`, and an unchecked use of such a result, no longer compile. Type tests, casts and reflection do not tell `Sink<Apple?>` from `Sink<Apple>` | MYT-499 |
| `<?>` and `Apple??` as type arguments | accepted: `new Box<?>()` was read as `new Box<>()` | a parse error | MYT-499 |
| Overriding `take(T[])` or `wrap(T?)` of a generic parent | `take(Apple[])` in a subclass of `Tray<Apple>` was rejected as a failed override (MT-E4001) | accepted, and a call on the subclass picks the override | MYT-499 |
| Calls through a parent type | an override with a nullable parameter (`wrap(Apple? x)`) never ran, and neither did an override of `f(T)` when the object's class was two or more levels below the generic parent: the parent's method ran instead. Plain classes were affected by the first | the override runs. **Behaviour change** for programs that relied on the parent's method | MYT-499 |

The `[]` half of MYT-499 (`implements Sink<Bag<Apple[]>>`) was fixed by MYT-595 and MYT-599; it has its own fixtures now.

Tests:
* `ArrayTestSuite`: 8 `myt655` fixtures, one also as `.mtc`; the benchmark `object_array_field_hot`.
* `PluginTestSuite` `setupFieldAccessTests`: 13 tests.
* `myt499` fixtures in the interface, generics and reflection suites; three language-server tests parse the clause instead of registering it by hand, or are new.

Filed: MYT-727 (class receivers bound to `Apple?`), MYT-728 (`@AllArgsConstructor` on generic classes and nullable fields), MYT-729 (leftover by-field array storage), MYT-730 (`setStaticField` type check), MYT-731 (constraints in `implements` clauses), MYT-732 (override check with type arguments).

## Unreleased — fields of a generic parent by bare name, array Object methods in JIT code, Promise member types (MYT-498, MYT-654, MYT-653)

| Area | Before | Now | Story |
|---|---|---|---|
| Fields inherited from a generic parent (`class Car extends Holder<Engine>`) | a bare read (`engine.start()`) failed with MT-E1001 "Variable 'engine' is not defined"; a bare write (`engine = e`) silently declared a new local and left the field unchanged; only `this.engine` worked | bare reads and writes reach the field: `=`, `+=`, `++`/`--`, static fields, at any depth, inside lambdas. The type is read through the extends clause (`T` is `Engine`), as for `this.engine`, and a write is type-checked against it. Private and final fields follow the plain-parent rules | MYT-498 |
| Other lookups of a generic parent | the parent was looked up by the clause as written ("Holder<Engine>") and never found. As a result: its no-arg constructor and field initializers never ran when a subclass constructor had no `super(...)` (the fields read 0); its static methods were "not found" (also through `Sub::m()`); a protected static was rejected at run time; an exception class with a generic parent could not be caught or listed in `@Throw`; `@AllArgsConstructor` left out the parent's fields; the equals/hashCode parent rule (MYT-274) was skipped | all of them find the parent. **Behaviour changes:** (1) `new Sub()` of `Sub extends Base<X>` runs Base's initializers and no-arg constructor. An implicit call to a parent constructor that does nothing (no initializers, empty body, an empty chain above it) is now skipped, for plain parents too, so `new ArrayList()` does not pay for its abstract bases. (2) A `@AllArgsConstructor` subclass of a generic parent takes the parent's fields first, typed through the clause (`T part` becomes `Engine part`, also at depth), and passes them to `super(...)`. (3) A generic parent that declares equals/hashCode requires the subclass to declare both. (4) A subclass of a generic parent no longer gets a structural equals over its own fields only | MYT-498 |
| Field store in a lambda | `f = v` on a field inside a lambda with parameters wrote through the first parameter ("SET_FIELD requires an object instance"), own fields included | stores the field | MYT-498 |
| `toString` / `hashCode` / `equals` on an array in JIT code | threw "JIT: cannot call method 'Object::hashCode'" once the calling function was JIT-compiled or its loop OSR-compiled (the interpreter answered) | the JIT gives the interpreter's answers: one implementation for both tiers (`vm/runtime/utils/ArrayObjectMethods`) | MYT-654 |
| Reflection on a `Promise<X>` type | `Method.getReturnType()` of an async method, `getParameterTypes()`, `Parameter.getType()`, `Field.getType()` of a `Promise<X>`, and `Class::forName("Promise<X>")`, threw ClassNotFoundException "Class not found: Promise" (source, `.mtc`, `.mtcLib`) | the built-in `Promise` class. `Promise<Done>` is closed (`getTypeArguments()` `[Done]`); `Promise<T>` through an open class erases to the open `Promise`; it is final with superclass `Object`, no members and one type parameter `T`. `isInstance` accepts any promise; `newInstance()` and `Array.newInstance` refuse it. A class the program declares named `Promise` wins | MYT-653 |

Tests:
* `GenericsTestSuite` `registerMyt498Tests`: 22 tests.
* The MYT-565 probes `probeInheritedFieldRead` and `probeInheritedFieldWriteBare` (tripwires flipped).
* `myt654ArrayObjectMethodsHotFunction` / `Osr` in the arrays suite.
* `setupMyt653Tests` in the reflection suite.
* The parity corpus gains a Promise parameter; the golden `reflectionDump.expected` changes on the RpJob and RpWorker lines.

Filed:
* MYT-724: `getClass()` on a promise value, and `Object.isInstance(promise)`.
* MYT-725: `Method.invoke` with a promise argument.
* MYT-726: the default content equals/hashCode ignores inherited fields.

## Unreleased — no object in a primitive slot, synthesis across files, native Object methods without a scan (MYT-649, MYT-652, MYT-650)

| Area | Before | Now | Story |
|---|---|---|---|
| An object into a `string` | any object went into a `string` variable, field or `string[]` element (`string s = new Foo();`, `s = obj;`, `h.name = obj;`, `string s = Class::forName("Shape");`, a field initializer), and the slot then held the object: string methods failed at run time and `== "..."` was false | **breaking:** "Type mismatch: cannot assign object to string", as for `int`. Only the `String` box goes in, and it is unboxed. A value typed `Object` or a type parameter needs an explicit conversion, as in Java. A literal `null` still goes into a `string` | MYT-649 |
| Primitive array elements | stores into an `int[]`, `float[]`, `bool[]` or `string[]` element were not type-checked: `names[0] = 5`, `counts[0] = 2.5`, `names[0] = [1, 2]` compiled and the element held the wrong value | **breaking:** checked as an assignment to a variable of the element type (`int` widens to `float`, a box is unboxed, `null` goes only into `string`) | MYT-649 |
| Primitive method parameters | an `int`, `float`, `bool` or `string` parameter of a method accepted any object | **breaking:** only the parameter's box, unboxed ("Method 'show' parameter 1 expects string but got object"). Free functions and constructors already rejected any object there, boxes included | MYT-649 |
| A box into a primitive slot | a `String`/`Int`/`Float`/`Bool` box stored into a primitive field or array element, or passed to a primitive parameter of a method, stayed a box (`h.name == "hello"` was false) | unboxed (`getValue()`), as variable declarations and reassignments already were | MYT-649 |
| Lombok, structural equality and proxies across files | a class declared in an imported file got no Lombok members (`Person::builder()`: "Static method 'builder' not found"), no `@Builder` companion and no structural `equals`/`hashCode`; an imported `@Proxyable` interface had no proxy class. A project or `.mtcLib` build, which compiles every file through an import, got none at all | the synthesis passes walk every imported module, so a class gets its members whatever file declares it. A local class extending an imported one sees its parent's fields (builder, all-args constructor) and its parent's `equals`/`hashCode` (the conflict rule below). Reflection agrees from source, `.mtc` and `.mtcLib` (the parity corpus's `RpPersonBuilder` exists) | MYT-652 |
| Imported int-only classes | an unannotated class with only `int` fields had synthesized `equals`/`hashCode` only when declared in the main file | wherever it is declared. The answers are those of the native fallback; reflection shows the synthesized methods (`getDeclaredMethod("equals", 1)`) | MYT-652 |
| Parent `equals`/`hashCode` conflict | a class whose parent declares its own `equals` or `hashCode` but which overrides only one or none failed with "Cannot compile null AST root"; with an imported parent it compiled | "Class 'Child' inherits from 'Parent' which declares its own hashCode/equals; 'Child' must override BOTH explicitly...", in one file or across files. An error thrown by an optimizer pass now reaches the user (the pass manager returned an empty AST) | MYT-652 |
| Native Object methods | `hashCode`, `toString` and `equals` of a class that declares none scanned every compiled function per call (the prefix fallback of the bytecode lookup, in each loaded program too): a class of 300 unrelated methods made such a loop 77 % slower with the JIT (68 % with `--no-jit`) | a per-program index from `Class::method` to its first function answers the fallback in O(1), in both tiers; it picks the same function the scan did, and is rebuilt when a function is registered. `object_native_methods_hot` is 61 % faster with the JIT and 55 % with `--no-jit`, its 300-method variant 77 % / 73 %, and the variant now costs what the plain script does (`docs/bench-baseline.md`) | MYT-650 |

Tests: `TypeCheckingTestSuite` pins every MYT-649 form (19 error fixtures: string variables, fields, field initializers, elements, `Object`, type parameters, `Class`, the wrong box, primitive elements, method and static-method parameters) and the boxes that still go in (`String` into every string slot, `Int`/`Float`/`Bool` into primitive slots, hot loops for the JIT) and the null literal; `arrays/pass/arrayTypeCasting.mt` now casts float to int (its golden recorded an `int[]` holding `10.7`). `LombokTestSuite` covers imported `@Data`, `@Builder` (also through a selective import and from `.mtc`), `@ToString` with both constructor annotations, a module two imports away imported twice, a local `@Builder` class extending an imported class, structural equality of an imported class, and the conflict error in one file and across files; `ReflectionTestSuite` a proxy of an imported interface; `ExeTestSuite` Lombok across the files of a project exe; the parity corpus now calls `RpPerson`'s Lombok members. `ExecutorIsolationTestSuite` drives `MethodResolver` on hand-built programs (misses build the index once, signatures, invalidation, loaded programs, clones, parity with the old scan); `ClassTestSuite` pins the native Object methods and `lib/Object.mt`'s bodies in both tiers; benchmarks `object_native_methods_hot` / `object_native_methods_filler_hot` (the same script, with a class of 300 methods).

## Unreleased — Method.invoke without its wrapper frame, method-handle close-out, import-free reflection spike (MYT-659, MYT-560, MYT-562)

| Area | Before | Now | Story |
|---|---|---|---|
| `Method.invoke`, `Constructor.newInstance`, `Field.get`, `Field.set` | each call ran a one-line `.mt` wrapper that called the engine | on a receiver typed `Method`, `Constructor` or `Field` the compiler calls the engine function directly (no frame for the wrapper): `reflection_handle_invoke_hot` 47 % faster with the JIT and 39 % faster with `--no-jit`, `reflection_field_getset_hot` 68 % / 54 %, `reflection_newinstance_hot` 40 % / 29 %; with the JIT a reflective call now costs what a lambda call does. Same exceptions and messages, a null receiver included | MYT-659 |
| The four wrappers | ordinary methods | **breaking:** `final`; a class that extends `Method`, `Field` or `Constructor` cannot override them ("Cannot override final method 'invoke'"). Such a subclass could not be used anyway: reflection accepts only the engine's own mirrors | MYT-659 |
| Stack traces through reflection | a `Method::invoke` (or `Constructor::newInstance`) line carried the call's line, and the invoked method's own line showed a meaningless location | no wrapper line; the invoked method's line names the line of the reflective call (a call from a script; a host call keeps the old form) | MYT-659 |
| Native calls | the interpreter copied the native's name on every call; JIT code looked a native up by name three times per call | the name is read in place, and JIT code caches the native per call site (as `CALL_STATIC` did): `reflection_getclass_hot` 18 % faster with the JIT | MYT-659 |
| Method handles | — | spike closed: the follow-up (MYT-659) made a handle unnecessary; outcome and a corrected startup figure in `docs/spikes/MYT-560-method-handles.md` | MYT-560 |
| Import-free reflection | — | spike, no engine change: options, measured startup cost and the recommendation (a lazy implicit import from a standard-library root) in `docs/spikes/MYT-562-import-free-reflection.md` | MYT-562 |

Tests: `ReflectionTestSuite_Myt659.cpp` checks that the four calls compile to the native (and that an interface receiver or `Class.newInstance` does not) and that each wrapper in `StdlibContract.hpp` `reflect::FORWARDERS` is final and only forwards its parameters; fixtures pin the exceptions, the null receiver, `?.`, the stack-trace line, a user class named `Method`, and a reflective call that re-resolves its own cached target. New canary `invokeAsyncSuspendsResumes.mt` (skipped): an async method invoked reflectively that suspends on a pending await never resumes, or resumes with a wrong local (MYT-716, found here). Filed: MYT-717 (`getClass()` on a null receiver cannot be caught), MYT-718 (the MYT-562 follow-up).

## Unreleased — interface method facts, closed supertypes, plugin function catalog (MYT-651, MYT-656, MYT-657)

| Area | Before | Now | Story |
|---|---|---|---|
| Bytecode format | version 19 | **version 20**: an interface method's async flag, its own annotations and each parameter's annotations; recompile older `.mtc` and `.mtcLib` files | MYT-651 |
| Annotations on interface methods | `@X function m();` in an interface did not parse (MT-E0005); annotations on its parameters parsed and were dropped | both allowed and checked as on a class method: `@Target` (`METHOD`, `PARAMETER`), duplicates, unknown names, defaults filled, constant-expression arguments folded; `@Override` must redeclare a method of an interface it extends (same name and parameter count); `@Throw` must name existing exception classes | MYT-651 |
| Reflection on interface methods | `isAsync()` false and no ASYNC modifier bit for `function async`; no method or parameter annotations | the async flag (`getModifiers()` 97 for a public async method), the method's and its parameters' annotations, from source, a `.mtc` and a `.mtcLib` (the MYT-548 canary is fixed) | MYT-651 |
| Async interface methods | `function async f(): int;` compiled in an interface | **breaking:** an async interface method returns `Promise<T>`, as an async class method does ("Async functions must return Promise<T> type") | MYT-651 |
| Generic supertypes | only `getSuperclass()` (raw) and `getInterfaces()` (a type argument naming a type parameter erased) | new `Class.getGenericSuperclass()` / `getGenericInterfaces()`, Java's: the supertypes read through the type's own arguments (`Sub extends Base<String>` gives `Base<String>`, `ArrayList<String>` gives `AbstractList<String>` / `[List<String>]`); one that still names a type parameter is raw. `getSuperclass()` / `getInterfaces()` unchanged | MYT-656 |
| Members of an open generic type | through `Sub2<T> extends Base<String>`, Base's members were declared by the open `Base` (`B` unsubstituted) | declared by `Base<String>`, types substituted: the rule of `getGenericSuperclass`. `Sub<T> extends Base<T>` is unchanged (the open `Base`) | MYT-656 |
| Plugin ABI `listFunctions` | the function names sorted, then the native names sorted; engine-internal natives (`__reflect_*`, `__json_*`, `__plugin_load`, ...) included | one list in byte order with no name twice, from the reflection core (`ProgramCatalog::functionNames`); internal names (`$` or `__` in front, `<` anywhere) left out, except `__native__` names. ABI version unchanged (2) | MYT-657 |
| Plugin ABI `hasFunction` | 1 for any registered function or native | 1 exactly for the names `listFunctions` lists: an internal native answers 0 | MYT-657 |

Tests: the reflection parity corpus gains an interface with annotated, `@Override` and async methods (`RpWorker`) and a class extending a closed generic (`RpSquareCell extends RpCell<RpSquare>`); the dumper prints the generic supertypes of every type, byte-identical from source, `.mtc` and `.mtcLib`.

## Unreleased — host convergence, method handles and interface proxies (MYT-559 to MYT-561)

| Area | Before | Now | Story |
|---|---|---|---|
| Plugin ABI `listClasses` | every registered name: import aliases (`MyInt` beside `Int`) and compiler-internal names (`$Lambda$…` with an address in it, `__…`) included | the classes `Library.getClasses` lists, from the reflection core (`ProgramCatalog`): one name per class, the class's own name, in byte order, with no import alias and no compiler-internal name. ABI version unchanged (2) | MYT-559 |
| Plugin ABI `hasClass` | 1 for any registered name | an import alias still answers 1; a compiler-internal name (`$` or `__` in front, `<` anywhere) answers 0. `makeObject` is unchanged | MYT-559 |
| `Json` deserialization | walked the class chain itself | takes its fields from the reflection core (`MemberLookup::forEachInstanceField`); behaviour unchanged and not slower (new fixtures pin private and protected inherited fields, three levels, statics, generics, value classes, no constructor run, and a name a subclass declares again) | MYT-559 |
| Embedding inventory | — | `docs/embedding-inventory.md`: every host-facing reflection function and plugin ABI entry, and whether it goes through the reflection core (the first sections of the MYT-485 inventory) | MYT-559 |
| Method handles | — | spike, no new API: a pre-bound handle saves about 1%, while `Method.invoke`'s own `.mt` wrapper frame is about 35% of its cost; decision and follow-up in `docs/spikes/MYT-560-method-handles.md`; new benchmarks `reflection_handle_{direct,invoke,bound,lambda}_hot` | MYT-560 |
| Interface proxies | — | experimental: `@Proxyable` on an interface generates its proxy class at compile time (`ProxySynthesisPass`); new `lib/reflect/Proxy.mt` with `InvocationHandler` and `Proxy::newProxyInstance(iface, handler)`. Version 1 rules and the spike verdict in `docs/spikes/MYT-561-interface-proxies.md` | MYT-561 |
| Docs | `json.md`'s serialize sample showed `{"name":"Alice","age":30}` | the real output (indented, `__type`, sorted keys) | MYT-559 |

## Unreleased — discovery, reflective arrays, closed-generic member views (MYT-556 to MYT-558)

| Area | Before | Now | Story |
|---|---|---|---|
| Discovery | `Library` could only `load` and `unload`; a script could not list classes | `Library::getLoaded()` (the main program, `Library::MAIN`, first), a `Library`'s `getClasses()` / `getInterfaces()` / `getClassesWithAnnotation(name)`, and `Library::findClassesWithAnnotation(name)` program-wide, sorted by name, from the loaded metadata (a `.mtcLib` without sources answers too) | MYT-556 |
| `Class.getLibrary()` / `getSourceFile()` | — | the library of a class or interface, and the file that declares it (from a `.mtc` or `.mtcLib` too, through the debug locations of its code; `""` when unknown) | MYT-556 |
| `Library` class | in `Library.mt` | in `Class.mt` (it names `Class` and `Class` names it); `Library.mt` imports `Class.mt` | MYT-556 |
| `Library.unload` | removed every class the library exported, the stdlib classes it bundled included: unloading a library that bundles `lib/reflect` removed the program's own `Class` | removes only what the library registered; `Library.unload(Library::MAIN)` throws `IllegalArgumentException`; a `Library` kept from before throws `IllegalStateException` | MYT-556 |
| `Library.load` inside a function | the program ended silently when the function returned (the library took the main program's slot in the VM) | works | MYT-556 |
| `ScriptInterpreter::resetForRebuild` | left loaded libraries half-loaded (classes cleared, still marked loaded: loading again did nothing) | releases them; they can be loaded again | MYT-556 |
| `lib/mtest` | suites named with `addClass` only | `TestRunner.discover()` adds every class with a `@Test` method | MYT-556 |
| Host API | — | `ScriptAPI::findClassesWithAnnotation(name)` (the rest of MYT-488 stays open) | MYT-556 |
| Reflective arrays | — | new `lib/reflect/Array.mt`: `Array::newInstance(componentType, length)`, `getLength`, `get`, `set` (conversions of `Field.set`, checks of a compiled store, `IndexOutOfBoundsException` for an index out of range); multi-dimensional creation throws `UnsupportedOperationException` | MYT-557 |
| Members of a closed generic type | the open class's member: a field `T v` of `Box<Int>` reported `T`, declared by `Box`, the same object as `Box`'s | **breaking:** a view of its own: types substituted (`Int`, `Int[]`, `List<Int>`; a method's own type parameters stay), declared by `Box<Int>`; through `Sub extends Base<String>` an inherited member is declared by `Base<String>`; static members stay the open class's | MYT-558 |
| `invoke` / `Field.set` through a closed type | a `T` parameter took anything (its erasure, `Object`) | takes the type argument (`Box<Int>.set` rejects a `string` with `IllegalArgumentException`) | MYT-558 |
| Constructor of a closed type | `getDeclaringClass()` was the open class (MYT-551), parameter types unsubstituted | `getDeclaringClass()` is the closed type; `getParameterTypes()` substituted | MYT-558 |

## Unreleased — field access, annotation surface, reflection docs and ABI stamp (MYT-553 to MYT-555)

| Area | Before | Now | Story |
|---|---|---|---|
| `Field.get` / `Field.set` on a static field | only `getInt(0)` / `setInt(0, v)`, for `int` fields, with no access, final or type check | `get(null)` / `set(null, v)` for a static field of any type (any receiver is ignored, as in Java), with every check below | MYT-553 |
| `Field.set` value | stored unchecked: an `int` field could end up holding a `Tag` | converted as an `invoke` argument is (`int` widens to `float`, `int` / `Int` box and unbox, a lambda fits a functional interface, `null` only into a `?` field); anything else **throws `IllegalArgumentException`** and the field keeps its value | MYT-553 |
| `Field.get` / `set` receiver | an object only; an object of another class silently got a new dynamic field; a shadowed `Base.tag` mirror wrote the subclass's `tag` | an instance of the declaring class (a value object can be read; writing one throws `UnsupportedOperationException`); null or another class throws `IllegalArgumentException`; the declaring class's own slot | MYT-553 |
| Final fields | an instance final was writable **without** `setAccessible`; a static final through `setInt` | Java's rule: an instance final needs `setAccessible(true)`; a static final is never written (`IllegalAccessException`) | MYT-553 |
| `Annotation.getName()` | `""` | the annotation's name | MYT-554 |
| `getAnnotations()` | on `Class`, `Constructor` and `Parameter` | also on `Field` and `Method` | MYT-554 |
| `@Inherited` | registered, ignored | a class annotation whose type is `@Inherited` is seen on subclasses through `getAnnotations` / `getAnnotation` / `hasAnnotation` (nearest first; the class's own wins); new `Class.getDeclaredAnnotations()` / `getDeclaredAnnotation(name)` see the class's own only. `@Inherited` itself may only be applied to an annotation declaration | MYT-554 |
| Class-valued annotation parameters | names only (`getClassName` / `getClassNames`) | also `getClassValue(key): Class` and `getClassValues(key): Class[]` (resolved like `Class::forName`, interfaces included) | MYT-554 |
| `Annotation.toObject()` | — | the annotation as an object: one public final field per parameter, defaults filled in, class values as `Class`; one object per annotation | MYT-554 |
| `Annotation` class | in `Annotation.mt` | in `Class.mt` (it names `Class`); `Annotation.mt` imports `Class.mt` | MYT-554 |
| Retention | documented as "only `@Retention(RUNTIME)` survives" | unchanged behaviour, now documented: only `@Retention(SOURCE)` is stripped; an annotation without `@Retention` is kept (pinned by a fixture) | MYT-554 |
| Raw reflection natives and handle accessors | the int-handle natives (`__reflect_forName`, `__reflect_getField(s)`, `__reflect_getMethod*`, `__reflect_getConstructor*`, `__reflect_*Annotation(s)`, `__reflect_invokeMethod`, `__reflect_invokeStaticMethod`, `__reflect_newInstanceWithArgs`, `__reflect_get/setFieldValue`, `__reflect_get/setStaticFieldValue`, ...) were registered, and `getNativeHandle()`, `getDeclaringClassHandle()`, `getClassHandle()` and `Field.getInt` / `setInt` existed | **breaking:** removed. The natives that stay are the private interface `lib/reflect` calls with a mirror's own id | MYT-555 |
| Reflection ABI | — | `Class.mt` carries `REFLECT_ABI` and checks it against the engine's (`__reflect_abiVersion()`) before the program's main code: a mismatched engine and `lib/reflect` stop with "lib/reflect expects reflection ABI 1, engine provides N; use the mTypeLib release that matches this mType" | MYT-555 |
| Reflection docs | samples that did not run, wrong method names | `website/docs/stdlib/reflect.md` rewritten; every sample on it (and the runtime samples of `annotations.md`) is a fixture of the new `docExamples` test suite, which also fails when a page and its fixtures drift apart | MYT-555 |
| Language server and VS Code grammar | — | completion after `Class::forName("X").` and on `Method` / `Field` mirrors is tested; the grammar highlights `Parameter`, `Modifier`, `AccessibleObject`, `Library` and the exception classes | MYT-555 |

## Reflection migration (MYT-543 to MYT-558)

One table for every breaking or deprecating change of the reflection stories above and below. Old libraries built against the removed natives fail to compile with an undefined-function error; recompile them against this release's `lib/reflect`.

| Old | New | Story |
|---|---|---|
| `x.getNativeHandle() == y.getNativeHandle()` | `x == y` (one mirror per type and member) | MYT-543, removed in MYT-555 |
| `new Field(...)`, `new Method(...)`, ... | the lookups (`getField`, `getMethod`, ...): the constructors are private | MYT-543 |
| `f.getType()` (string) | `f.getTypeName()`; `getType()` is a `Class` | MYT-546 |
| `m.getReturnType()` (string) | `m.getReturnTypeName()` | MYT-546 |
| `getParameterTypes()` on `Method` / `Constructor` (`string[]`) | `getParameterTypeNames()` | MYT-546 |
| `cls.getInterfaces()` / `cls.getTypeParameters()` (`string[]`) | `getInterfaceNames()` / `getTypeParameterNames()` | MYT-546 |
| `f.getType() == "int"` (now MT-E2007) | `f.getTypeName() == "int"` | MYT-546 |
| `x.getDeclaringClassHandle()` | `x.getDeclaringClass()` | MYT-546, removed in MYT-555 |
| `(mods & 64) != 0` for a value class | `Modifier::isValue(mods)` | MYT-546 |
| `string name = arr.getClass();` (an array) | `arr.getClass().getName()` | MYT-547 |
| a class declaring `getClass()` | rename it: `Object.getClass()` is final | MYT-547 |
| `obj.getClass()` without importing `lib/reflect/Class.mt` | add the import | MYT-547 |
| `getMethod("show", 1)` with two one-parameter `show`s | `getMethod("show", [Class::forName("Label")])` | MYT-550 |
| `__reflect_invokeStaticMethod(...)` | `m.invoke(null, args)` | MYT-550, removed in MYT-555 |
| `__reflect_invokeMethod(obj, m.getNativeHandle(), args, ...)` | `m.invoke(obj, args)` | MYT-555 |
| `__reflect_newInstanceWithArgs(...)` | `ctor.newInstance(args)` | MYT-555 |
| `__reflect_forName("X")` and the other int-handle natives | `Class::forName("X")` and the `lib/reflect` API | MYT-555 |
| a non-static `@BeforeAll` / `@AfterAll` | make it `static` | MYT-550 |
| `catch (SomeException e)` around `invoke` / `newInstance` for the target's exception | `catch (InvocationTargetException e)` and `e.getCause()` | MYT-552 |
| `f.getInt(0)` / `f.setInt(0, v)` on a static field | `f.get(null)` / `f.set(null, new Int(v))` | MYT-553, removed in MYT-555 |
| `f.set(obj, v)` with a value of the wrong type (stored silently) | pass a value of the field's type (`IllegalArgumentException` otherwise) | MYT-553 |
| writing an instance `final` field without `setAccessible(true)` | call `setAccessible(true)` first; a `static final` cannot be written | MYT-553 |
| `Annotation.getName()` returning `""` | it returns the name | MYT-554 |
| `getAnnotations()` / `getAnnotation()` on a class whose superclass carries an `@Inherited` annotation now include it | `getDeclaredAnnotations()` / `getDeclaredAnnotation()` for the class's own | MYT-554 |
| `Class::forName(a.getClassName(k))` | `a.getClassValue(k)` | MYT-554 |
| a class of your own named `Library` in a program that imports `lib/reflect/Class.mt` | rename it: `Class.mt` declares `Library` | MYT-556 |
| `Box<Int>`'s member `.getDeclaringClass()` expected to be `Box` | it is `Box<Int>`; `getDeclaringClass().getRawName()` gives `Box` | MYT-558 |
| `closed.getField("v") == open.getField("v")` | `false` now: compare the declarations' names, or look both up through one type | MYT-558 |
| `Box<Int>`'s field or method types read as `T` | they are the type arguments (`Int`); `getTypeName()` still gives `"T"` | MYT-558 |
| passing an argument of another type for a `T` parameter through a closed type | pass the type argument (`IllegalArgumentException` otherwise) | MYT-558 |

## Unreleased — exact invocation, exact constructors, InvocationTargetException (MYT-550 to MYT-552)

| Area | Before | Now | Story |
|---|---|---|---|
| `Method.invoke` | looked the method up again by name and argument count on the receiver: a same-arity overload could run instead (`show(int)` for `show(Label)`) | runs exactly the method the `Method` denotes; an instance method dispatches by its signature on the receiver's class (an override runs, as in Java and C#; private and final methods do not dispatch), a `Method` of an interface runs the receiver's implementation | MYT-550 |
| Static methods | only through the raw `__reflect_invokeStaticMethod` | `invoke(null, args)` (the parameter is `Object? instance`); a receiver passed to a static method is ignored | MYT-550 |
| Receivers | objects only (`Int`, `String` and other value classes were refused) | value objects too, and a raw primitive is boxed; null for an instance method, or a receiver of another class, throws `IllegalArgumentException` | MYT-550 |
| Arguments | passed unchecked | checked and converted before the method runs, as a compiled call converts them: `int` widens to `float`, `int` / `Int` box and unbox, a lambda passes to a functional interface, `null` only to a `?` parameter; a wrong count or an argument that does not fit throws `IllegalArgumentException` | MYT-550 |
| Lookup by types | `getMethod(name, n)` / `getConstructor(n)` only (the int natives took a type array and used its length) | `getMethod(name, Class[])`, `getDeclaredMethod(name, Class[])`, `getConstructor(Class[])`, `getDeclaredConstructor(Class[])`: the declared types, or their erasure (`Object` for `T`, `Box` for `Box<Int>`), or on a closed generic the type arguments | MYT-550, MYT-551 |
| `getMethod(name, n)`, `getConstructor(n)` | the first overload with `n` parameters | **breaking:** `IllegalArgumentException` when more than one visible signature has `n` parameters (inherited ones count: `Object`'s `equals(Object)` beside a class's `equals(Point)`) | MYT-550 |
| `Constructor.newInstance` | built the object by class name, choosing the constructor again from the arguments (the first of an arity for object arguments) and dropping a closed generic's type arguments | runs exactly its constructor with the arguments checked as `invoke`'s; a constructor looked up through `Box<Int>` is its own `Constructor` and makes a `Box<Int>` (its `getDeclaringClass()` stays `Box`) | MYT-551 |
| `Class.newInstance()` | the public no-argument constructor; a private or missing one gave `NoSuchMethodException` | Java's rules: a non-public one `IllegalAccessException`, none `InstantiationException`; a closed generic keeps its type arguments | MYT-551 |
| A value class built through reflection | a heap object | a value object, as `new` makes it | MYT-551 |
| An exception thrown by the invoked method or constructor | reached the caller as it was thrown | **breaking:** wrapped in the new `InvocationTargetException` (a `ReflectiveOperationException`): `getCause()` is the thrown object, the message is `"<Type>: <its message>"`, the stack trace is the cause's. Not wrapped: errors of the reflective call itself, an async method's rejection, and calls through `ScriptAPI` / plugins | MYT-552 |
| `Exception` | `message`, `stackTrace`; two zero-argument constructors | a nullable `cause` with `getCause()`, and `(string msg, Exception? cause)` constructors on `Exception`, `RuntimeException` and `ReflectiveOperationException`; one zero-argument constructor (message "An exception occurred", the one that ran before) | MYT-552 |
| `lib/mtest` | `@BeforeAll` / `@AfterAll` ran on a shared bootstrap instance | they must be static and run with no instance (a non-static one fails the suite's tests); test results classify what the test threw, not the wrapper | MYT-550, MYT-552 |

Migration: see [Reflection migration](#reflection-migration-myt-543-to-myt-555).

For hosts: `VirtualMachine` gains `resolveDeclaredTarget(method, definingClass)` (no dispatch), `resolveOverrideTarget(receiverClass, method, declaringClass)` (dispatch by the exact signature) and `constructWith(classDef, typeBindings, constructor, args)` (a given constructor, nothing selected by the arguments). `ScriptAPI::callMethod` / `callStaticMethod` / `createObject` are unchanged and receive the script's own exception. Bytecode compiled against the old `Exception` keeps its own copy of the class; recompile to get `getCause()`.

## Unreleased — getClass() for every value, reflective calls across libraries, load-path parity (MYT-547 to MYT-549)

| Area | Before | Now | Story |
|---|---|---|---|
| `x.getClass()` | four behaviours: an object's `Class`; the string `"Object"` with `lib/Object.mt` imported; an array's name as a string (`"int[]"`); on a lambda it called the lambda | a `Class` for every value, compiled to one native call: an object or value object gives its class (closed for a generic instance, `Box<Int>`), a raw `int` / `float` / `bool` / `string` its box class (`Int`, ...), an array its array `Class` (`isArray()`), a lambda the one `lambda` `Class`. Any static receiver type works (an interface, a type parameter, an array, `Object`), and so does `super.getClass()`; `x?.getClass()` is null for a null `x` | MYT-547 |
| `getClass()` without `lib/reflect/Class.mt` | compiled, then failed at run time with an error no `catch` saw | a compile error naming the import; where the compiler cannot see it (a reflective call, older bytecode, the FFI) a catchable `UnsupportedOperationException` naming it | MYT-547 |
| `Object.getClass()` | overridable; `lib/Object.mt` declared `getClass(): string` | final (a class cannot declare its own `getClass()`); not declared in `lib/Object.mt` | MYT-547 |
| The `lambda` mirror | `isPrimitive()` true | false | MYT-547 |
| `lib/mtest` exception names | parsed from `toString()`, so a subclass without its own `toString` reported its parent's name | `getClass().getName()`; `assertThrows` and `@Test(expected = ...)` accept the class or a subclass, as JUnit does | MYT-547 |
| A reflective call (`Method.invoke`, `Constructor.newInstance`, static invoke), `ScriptAPI::callMethod` / `callStaticMethod` / `createObject` and plugin calls, into or out of a `.mtcLib` | the target was looked up in the main program only: a call into a library said "has no bytecode" (a non-trivial constructor too); a call from library code into the main program ran the library's bytecode | the target is found in whichever loaded program holds it and runs in that program; the lookup is cached per definition | MYT-549 |
| `Method.invoke` of `toString`, `equals`, `hashCode` or `getClass` on a class that does not declare it | "Method 'Object::toString' has no bytecode" | answered natively, as a direct call is | MYT-549 |
| A breakpoint in a library's code | matched against the main program's source map | the executing program's | MYT-549 |
| `.mtc` and `.mtcLib` classes without `extends` | no superclass: `getSuperclass()` null, `Object`'s methods not inherited, and a `.mtcLib` class did not convert to `Object` in a consumer's compile ("cannot assign LibGreeter to Object", MYT-648) | `Object` is their superclass, as from source | MYT-548 |
| Annotations on `.mtcLib` classes | none at all (class, field, method, constructor, parameter); the library's annotation declarations were not registered | restored as from a `.mtc`, with the defaults of omitted parameters | MYT-548 |

Migration (MYT-547): see [Reflection migration](#reflection-migration-myt-543-to-myt-555).

For hosts: `ScriptAPI::getClass` answers every value (a raw `1` gives the `Int` class; null still throws `ObjectException`). `VirtualMachine` gains `resolveInstanceTarget` / `resolveStaticTarget` / `resolveConstructorTarget`, `invokeResolved`, `constructResolved`, `isCurrent` and `getProgramTag` (`vm/runtime/utils/ResolvedCallTarget.hpp`): a resolved target is rejected ("Stale call target") once the VM's programs change (a library loaded or unloaded, `setProgram`, `resetForRebuild`). `ConstructorDefinition::getCallSiteCache()` is replaced by `getCallTargetCache()`, also on `MethodDefinition`. `reflection::ClassMirrors::mirrorFor(type)` gives the mirror of a static type (for `T::class`, MYT-43).

Tests: the reflection parity suite (`reflection/parity/`) dumps the reflective surface of a corpus of every class kind and requires the dump from source, from a `.mtc` and from a `.mtcLib` whose sources were removed to be byte-identical (both tiers). Found and not fixed (reported): `Method.getReturnType()` of an async method (`Promise<X>`) throws "Class not found: Promise"; Lombok members of a class in an imported file are not visible to the importing program (so the corpus's `RpPersonBuilder` is not found; fixed in MYT-652); an interface method's async flag and parameter annotations are not reflected (canary `MYT-548 interface method facts`, MYT-651); inside JIT-compiled code, `toString` / `hashCode` / `equals` on an array receiver fail ("JIT: cannot call method").

## Unreleased — a Class for every type, complete compiled metadata, member types as Class (MYT-544 to MYT-546)

| Area | Before | Now | Story |
|---|---|---|---|
| `Class::forName` of an interface, a primitive (`int`, `float`, `bool`, `string`, `void`) or a closed generic with an interface argument (`Box<Source<Num>>`) | `ClassNotFoundException` | a `Class` of that kind; `forName("int[]").getComponentType()` is the `int` mirror (it threw) | MYT-544 |
| `Class.isInterface()` | always false | true for an interface, open or closed (`Comparable<Int>`) | MYT-544 |
| `Class.isAssignableFrom` | equal names or the superclass chain | interfaces transitively (an interface a superclass implements, one an interface extends), closed generics by their arguments, arrays invariant (`Animal[]` does not accept `Dog[]`; `Object` accepts every array), `Object` accepts every interface, primitives only themselves (no boxing), a type parameter through its bounds | MYT-544 |
| `Class.isInstance` | only the raw native, false for every value object | `isInstance(Object?)` in `Class.mt`: the `isClassOf` test for every kind (value objects, interfaces, arrays); null is never an instance | MYT-544 |
| New on `Class` | — | `isPrimitive()`, `isValueClass()`, `isTypeParameter()`, `getBoxedType()` / `getUnboxedType()` (`int` ↔ `Int`), `getBounds()` (`[Object]` when none is declared; `T extends Comparable<T>` gives `Comparable`), `newInstance()` (the public no-argument constructor; an interface, array, primitive or type parameter throws `InstantiationException`) | MYT-544 |
| An interface's mirror | none | lists its methods (own with `getDeclaredMethods()`, inherited too with `getMethods()`, each declared by its interface, public and abstract; `invoke` runs the receiver's implementation), the interfaces it extends, its annotations; no fields, constructors or superclass. It holds the interface weakly and goes stale when the interface is removed (after a run, or a library unload) | MYT-544 |
| Type parameters | names only | `Class` mirrors (`getTypeParameters()`), one per declarer and position: `T` of `Box` and `T` of `List` differ | MYT-544, MYT-546 |
| `.mtc` / `.mtcLib` format | version 18, declared in two files; a loaded method had no async or synthetic flag (`isAsync()` false, a synthesized `equals`/`hashCode` listed by `getDeclaredMethods()`), no type parameters, no bounds; classes no visibility | version 19, one constant (`vm/bytecode/BytecodeFormatVersion.hpp`); method async, synthetic, type parameters with bounds and link name; constructor link name; class visibility and bounds; interface annotations and bounds. An older file is rejected: recompile it (and exported builds) | MYT-545 |
| `@X interface I` | a parse error ("Expected 'interface' keyword") | parsed, validated as a class annotation (`@Script` and `@EntryPoint` rejected: they need a class), kept in metadata, reported by reflection | MYT-545 |
| Method, constructor and field definitions (C++) | no declaring class, no link name | `getDeclaringClassName()`; `getLinkName()` is the function-table key (`MemberLinkName`), the same from source and from a load | MYT-545 |
| `Field.getType()`, `Method.getReturnType()`, `Method.getParameterTypes()`, `Constructor.getParameterTypes()`, `Class.getInterfaces()`, `Class.getTypeParameters()` | strings; a method's class-typed parameter or return read `"Object"`, a `string` one `"String"` | `Class` / `Class[]` (`void` is a primitive `Class`); the strings moved to `*Name()` (table below), canonical (`"Box<Int>"`, `"int[]"`, `"string"`). A type that mentions a type parameter is erased in the `Class` form (`Box<T>` → `Box`, `T[]` → `Object[]`), as Java's `getReturnType` does; the `*Name()` form keeps the declared text | MYT-546 |
| New on members | — | `Field.isNullable()`, `Method.isReturnNullable()`, `Parameter.getType(): Class` and `isNullable()`, `getDeclaringClass(): Class` on `Field`, `Method` and `Constructor`, `Method.getTypeParameters()`, `Method.isSynthetic()` | MYT-546 |
| `Method.isGeneric()` | true for any method with a parameter or a return type | true only when the method declares type parameters (`<U>`) | MYT-546 |
| Class modifier bits | `VALUE = 64` (the bit of `ASYNC`: `Modifier.isAsync` was true for a value class); no visibility | `PUBLIC` (1) or `PRIVATE` (2, a `private class`), `FINAL` (16; value classes are final), `ABSTRACT` (32), `VALUE` (256), `INTERFACE` (512); `Modifier.SYNTHETIC` (128), `VALUE`, `INTERFACE` and their `is*`. Arrays and primitives report 49 (was 48) | MYT-546 |
| `Class.toString()` | `Object`'s | `getName()`, so `"type: " + f.getType()` prints the name | MYT-546 |
| `lib/reflect` layout | `Field.mt`, `Method.mt`, `Constructor.mt`, `Parameter.mt` held their classes | `Class.mt` holds `Class`, `Field`, `Method`, `Constructor` and `Parameter` (an import cycle is an error); the four files import it, so `import * from` any of them still works (a selective `import { Field } from "Field.mt"` does not) | MYT-546 |

Migration (MYT-546): see [Reflection migration](#reflection-migration-myt-543-to-myt-555).

Names in the string forms are canonical now: a method's `string` return printed `String`, its class-typed parameters `Object`; they print `string` and the class's name. `new Parameter(...)` takes the parameter's `Class`, type name and nullability.

For hosts: `ScriptAPI::classOf` resolves every kind; `ScriptAPI::isInstanceOf(value, Class)` is `Class.isInstance`. `reflection::ClassNameResolver` is replaced by `TypeMirrorFactory::forName` (over `TypeNameResolver`); `Environment::ServiceHooks` gains `onInterfaceRemoved` (fired by `removeInterface` and `cleanupUnusedInterfaces`; a library unload removes interfaces through the `Environment` now). The unused native `__reflect_getParameterType` is removed; `__reflect_newInstance` runs the no-argument constructor (it built an instance without running one).

`f.getType() == "int"` no longer compiles (MT-E2007: `==` on an object and a string), the intended signal of the break. Found while testing, not fixed: `string s = f.getType();` does compile, and `s` then holds the object (concatenation prints its `toString()`, `s == "Name"` is false) — the DI fixture `annotation/pass/di_field_injection_pass.mt` failed at run time that way until it was migrated. (Fixed in MYT-649: a compile error now.)

## Unreleased — reflection foundation: typed errors, member identity, interned mirrors (MYT-541 to MYT-543)

| Area | Before | Now | Story |
|---|---|---|---|
| A failed reflective operation (missing field, method or constructor; private member without `setAccessible(true)`; `newInstance` of an abstract class; a bad argument) | a C++ `RuntimeException` that no script `catch` matched: the script ended (only `Class::forName` failures were catchable) | a typed exception from `lib/exceptions`: `NoSuchFieldException`, `NoSuchMethodException`, `IllegalAccessException`, `InstantiationException`, `ClassNotFoundException` (all `ReflectiveOperationException`, a `RuntimeException`) or `IllegalArgumentException`; messages unchanged. `lib/reflect` imports them. Without them loaded, the nearest loaded ancestor is thrown with the intended class name in front of the message | MYT-541 |
| `Constructor.newInstance` on an abstract class | built an instance of the abstract class | `InstantiationException` ("Cannot instantiate abstract class: X") | MYT-541 |
| A non-public member through `getField` / `getMethod` / `getConstructor` | aborted the script | `NoSuchFieldException` / `NoSuchMethodException` (Java's rule), same message | MYT-541 |
| `getDeclaringClassHandle()` on a member reached through a subclass | the subclass | the class that declares the member (for a closed `Box<Int>`, the open `Box`) | MYT-542 |
| A member reached through a subclass and through its declaring class | two handles | one (members are keyed by declaring class and definition) | MYT-542 |
| `Class.getFields()` | the class's own public fields | public fields including inherited ones, own first; a closer declaration of a name hides the farther one. `getDeclaredFields()` is unchanged | MYT-542 |
| Same-arity overloads | shared one handle when their parameter types printed alike (two lambda parameters), and releasing one dropped the other's lookup cache entry | always distinct; `getMethod(name, n)` keeps returning the first declared overload | MYT-542 |
| An inherited static method invoked through a subclass (`__reflect_invokeStaticMethod`) | "cannot find method ... on class 'Child'" | runs on the declaring class | MYT-542 |
| `a.getClass() == b.getClass()`, `Class::forName("X") == Class::forName("X")`, repeated `getField` / `getMethod` / `getConstructor` / `getAnnotation` | false: every call built a new wrapper | true: one canonical object per class (open, closed and array), member and annotation, built by the engine; `forName("Box<Int>") == new Box<Int>(..).getClass()`. `getNativeHandle()` is deprecated | MYT-543 |
| Constructing a `Field`, `Method`, `Constructor` or `Annotation` in script code | allowed (public constructors taking a raw int handle) | a compile error (private constructors); the natives `lib/reflect` uses take the mirror object and refuse one reflection did not create ("Forged reflection mirror") | MYT-543 |
| Constructor access (`new X()` on a private or protected constructor) | checked only when the `new` ran (and not on the JIT's trivial-constructor path) | also checked at compile time, with the same rule and message | MYT-543 |
| `setAccessible(true)` | per lookup (each lookup was a new object) | on the member's one mirror, so it applies to every holder of that member | MYT-543 |
| `ScriptAPI::getClass`, `classOf`, `isInstanceOf(value, Class)`, `getGenericArguments` | went through the script's `Class.forName` and read the `_nativeHandle` field by name | use the reflection core directly; return the canonical `Class` | MYT-543 |

For hosts and library authors (MYT-543): the reflect classes (`Class`, `Field`, `Method`, `Constructor`, `Annotation`, `AccessibleObject`) are part of the stdlib contract (`constants/StdlibContract.hpp`); the engine writes their fields by slot. A `lib/reflect` from this release needs this engine (it calls the `__reflect_*Mirror` natives). The int-handle natives were to stay for one release; MYT-555 removed them in this same release, so an older `lib/reflect` no longer runs on it (it fails to compile with an undefined-function error), and `Class.mt` now checks a reflection ABI stamp.

## Unreleased — reflection foundation, first stories (MYT-538 to MYT-540)

| Area | Before | Now | Story |
|---|---|---|---|
| Where reflection state lives | one process-wide registry of handles, shared by every interpreter; a rebuild released only class, field, method and constructor handles, and handle numbers restarted at 1 when the test harness cleared it | each `Environment` owns a `ReflectionContext` (installed by `ReflectionNatives::registerAll`, which can run twice), handed to every reflection native; nothing reflection-related is process-wide but the counter that numbers epochs | MYT-540 |
| A reflection handle (the int behind `Class`, `Method`, `Field`, `Constructor`, `Annotation`) | a serial counted from 1, narrowed to 32 bits by several natives; after a rebuild an old number could name nothing or, once numbers restarted, another class; a number from another interpreter resolved to that interpreter's class | carries its context's epoch (`epoch << 32 \| serial`, always positive). A handle from before a rebuild fails with "Stale reflection handle: issued before the environment was rebuilt", one to a class whose library was unloaded with "Stale reflection handle: its class was unloaded", one from another interpreter with "Reflection handle belongs to another interpreter". It never resolves to another definition | MYT-540 |
| `Environment::resetForRebuild` | left reflection state alone (the interpreter released class handles itself) | resets the reflection context: every entry dropped, a new epoch | MYT-540 |
| Unloading a library | its classes stayed reachable through reflection handles, which kept their definitions alive | the handles of its classes, their members, annotations, closed generic and array mirrors are dropped (`Environment::removeClass`) | MYT-540 |
| Reflection tests | 6 of 7 error tests passed on any exception; known defects had no test | every error test pins its message; 4 pins of behaviour the rewrite keeps; 17 skipped script canaries, 3 skipped library canaries and 1 host canary (now passing) name the story that flips each | MYT-538 |
| Reflection benchmarks | only `reflection_lookup_hot` | `reflection_invoke_hot` (two call depths), `reflection_static_invoke_hot`, `reflection_newinstance_hot`, `reflection_field_getset_hot`, `reflection_getclass_hot`, `reflection_discovery_scan`; baseline in `docs/bench-baseline.md` | MYT-539 |

For hosts (MYT-540): an `api::Class` (or a raw handle) kept across `ScriptInterpreter::resetForRebuild` now fails with the stale-handle error instead of answering for whatever the old number named. Get the class again after a rebuild. `ReflectionNatives::cleanup()` is a no-op; `cleanup(env)` resets that environment's context. Code that held `reflection::ReflectionHandleRegistry` uses `reflection::ReflectionContext::of(env)` (or the native's `userData`).

Found while writing the canaries, not fixed: one `await` on `Method.invoke` of an async method gives a promise, not the value (a Promise of a Promise, MYT-647); `getParameterTypes()` reports a class-typed parameter as `Object` (MYT-546); a class of a `.mtcLib` does not convert to `Object` in the consumer's compile (MYT-648); a JIT-compiled top-level function that calls a void top-level function crashes (heap corruption, every build since 2026-12-04; MYT-646).

## Unreleased — follow-ups (MYT-643 to MYT-645)

| Area | Before | Now | Story |
|---|---|---|---|
| A rejected network promise (`TcpSocket`, `Http`, DNS) | rejected with its text only (`connection:...`), so `await` threw a `RuntimeException` with no object that no `catch` matched: the script ended with "Error at <unknown>:1:1: User exception thrown: RuntimeException" | rejects with a `ConnectionException`, `TimeoutException`, `DnsException` or `HttpException` (a `NetworkException` without a known prefix), whose `getMessage()` is the text after the prefix; `catch (ConnectionException e)`, `catch (NetworkException e)` and `catch (Exception e)` all match. `TcpSocket` and `Http` import those classes | MYT-644 |
| Any other awaited promise rejected with text only (a native's `reject(text)`, a task that failed in C++) | the same uncatchable `RuntimeException`, located at `<unknown>:1:1` | a `RuntimeException` (or `Exception`, whichever the script loaded) carrying the text, located at the `await` | MYT-644 |
| `TcpServer.listen` that cannot bind | ended the script with a native error | throws a `ConnectionException` ("bind failed on port ..."); listening twice is a `NetworkException` | MYT-644 |
| `TcpServer` on a free port | no way to learn the port | `listen(0)` lets the system pick one and `getPort()` returns it; `listen(port, host)` listens on one IPv4 address (`"127.0.0.1"`: only this machine, no firewall prompt) | MYT-644 |
| An exception inside a call from native code into the VM (`Method.invoke`, `Constructor.newInstance`, a lambda or method a host or plugin calls, `ScriptAPI::callFunction`) | the handler search also unwound the frames below the call, and the call then put a copy of them back. Objects those frames allocated on the stack were released twice (a later allocation could share storage: an access violation with the JIT), a `catch` in the frame that made the native call ran with that frame's locals gone, as did the script after a native that swallowed the exception, and an exception thrown by a function re-entered by name was returned as that call's result when the caller had a `try` around it | the search stops at the call; the frames below it are searched once, by their own loop, after the exception has crossed the native call | MYT-643 |
| The cost of a call from native code into the VM | each call copied the whole call stack (about 430 bytes a frame) on entry and assigned it back on exit, also for a constructor with nothing to run: memory grew with the square of a reflective recursion's depth (1500 levels on an 8 MB stack: 933 MB, 0.3 s) | each call keeps the call stack's depth and pops back to it (the same recursion: 18 MB, 0.1 s). JIT-compiled code that calls a lambda or a constructor through the VM is faster: `lambda_call_hot` -24%, `lambda_closure_hot` -21%, `collection_foreach_lambda_hot` -11%, `reflection_lookup_hot` -7% | MYT-643 |
| Copying a `BytecodeProgram` | an implicit copy of a program that had run carried inline caches pointing into the original and at that run's classes | not copyable; `clone()` copies a program no VM has taken and throws `std::logic_error` for one that a VM has. The `.mtcLib` builder takes its program by move, and loading a library no longer copies the library's whole program | MYT-645 |

For hosts (MYT-643): `VirtualMachine::executeFunction` (`ScriptAPI::callFunction`) called from a native that a script calls inside `try` now throws the exception to that `try`, instead of returning the exception object as the result.

For hosts (MYT-644): `net::runAsync` / `runAsyncVoid` take the environment (`ctx.env`) as an optional last argument; with it a failure rejects with a `Network*Exception` instance. `getError()` keeps the raw `"connection:..."` text either way.

For hosts (MYT-645): `BytecodeProgram` is move-only. To run the same source twice, compile it again, or `clone()` the program before any VM takes it.

## Unreleased — fixes (MYT-640 to MYT-642)

| Area | Before | Now | Story |
|---|---|---|---|
| A recursion through native callbacks: reflection's `Method.invoke` and `Constructor.newInstance`, a `toString()` run by a string concatenation | each level runs a nested interpreter loop on the native stack; past ~210 levels (1 MB stack) the process ended with 0xC00000FD and no message, in both tiers | ends with a located error, "Stack overflow: the native stack is exhausted by nested calls from native code into the script", with the last frames of the call stack. About 180 levels fit in 1 MB | MYT-642 |
| A script exception thrown inside nested native callbacks | ended the process with 0xC00000FD when it had ~45 levels to cross: each level rethrew inside its catch block, and those stack up on the native stack | reaches its `catch` from any depth the recursion itself can reach | MYT-642 |
| Network natives (`Http`, `TcpSocket`, DNS): where the result is built | a worker thread built the script values (the `HttpResponse` and its header map, the address array), using the instance pool and the class registry while the VM thread ran; with no event loop it also settled the promise, and ran whatever awaited it, on the worker thread | the worker returns plain data; the VM thread builds the values and settles the promise when the event loop runs | MYT-640 |
| `EventLoop::post`, called by network threads | pushed onto a queue the VM thread swaps out, with no lock. A script that echoes 20 messages over a loopback `TcpServer` ended with an access violation in 7 runs of 10 (both tiers) | locked: the same script completes in every run (20 of 20). A worker that outlives its interpreter finds the loop's inbox closed and touches nothing | MYT-640 |
| The event loop while a network operation is in flight | stopped when no task was suspended, so a body that awaits a network promise from a native callback (an async `TcpServer` handler, an async method a host calls) could be left unfinished | has work until the operation completes: `EventLoop::run` (within its 10-second limit) and a host's `while (loop->tick())` keep going, so a script that ends with a receive nobody answers now waits for it | MYT-640 |
| A callback posted to the event loop that throws | took every callback and completion queued behind it in the same tick with it | what is behind it stays queued for the next tick | MYT-640 |

For hosts (MYT-640): an async network native now creates the VM's event loop if there is none, and its promise settles only when the host ticks that loop (`vm->getEventLoop()->tick()`), as a task scheduled by `ScriptAPI::callMethod` already does.

For hosts (MYT-642): a call into the VM (`invokeMethod`, `invokeLambda`, `createObject`, `callFunction`) now needs free native stack: 128 KB, or a quarter of the calling thread's stack when that is less, so a thread with a small stack can still call. With less, the call fails with the stack-overflow error above.

Test harness (MYT-641): `TestCase` built a second interpreter for every test and kept it alive until the test ended; it is gone (the validation cache it cleared was its own). `GC::reset` now keeps the tracked objects of an interpreter that is alive, so the reset between tests no longer leaves a live interpreter's reference cycles uncollectable, and the harness clears reflection handles process-wide only when no interpreter is alive.

That second interpreter had been hiding a use-after-free (MYT-641): a copy of a `BytecodeProgram` kept frame-name tables that pointed into the program it was copied from, and read freed memory once that one was gone (the rebuild test copied a program, then freed the original; without the extra interpreter that suite crashed in 2 runs of 25 with `--no-jit`). A copy now builds its own tables. (Since MYT-645 a program is not copyable at all: see above.) The rebuild test now loads a freshly compiled program, as a host does.

## Unreleased — fixes (MYT-632 to MYT-637)

| Area | Before | Now | Story |
|---|---|---|---|
| A store to a `final` field: `obj.f = v`, `obj.f++`, `arr[i].f = v`, `super.f = v` | compiled; went through with the JIT and inline caches on (the default), refused at run time only with `--no-jit` | a compile error unless it is `this.f = v` in a constructor of the class that declares the field ("Cannot assign to final field 'f' of class 'C' outside a constructor of 'C'"); a lambda written in a constructor, a subclass constructor and another object of the class count as outside. A second store by the constructor itself is refused at run time in both tiers | MYT-632 |
| Postfix `x++` / `x--` read as a value | yielded the new value (`int b = a++` gave `b == a`; `xs[i++]` read the element at the new index) | yields the value before the change, on locals, globals, fields, static fields, value-object fields and array elements; prefix yields the new value | MYT-633 |
| Code that relied on the old postfix value | `i = i++` incremented `i` | `i = i++` leaves `i` unchanged, as in Java and C# (a loop with it as its update no longer ends). One fixture in the repository did this (`castInForLoop_pass.mt`, now `i++`); the library and the examples have none | MYT-633 |
| `a[i]++` / `a[i]--` | stored nothing (computed `a[i] + 1` and left it on the stack) | stores the element; the array and the index are evaluated once | MYT-633 |
| `C::s++` read as a value, or as a `for` loop's update | left no value (`int x = C::s++` read a stray stack value) | yields the old value; as a loop update it is a statement | MYT-633 |
| `++` / `--` on anything else (`f()++`) | compiled to `f() + 1` | compile error | MYT-633 |
| `lib/math` `Matrix3f`, `Matrix4f`, `Quaternion` | did not compile (static calls written `Class.method()`) | compile; `Class::method()` | MYT-634 |
| `new T[n]` for a type parameter `T` (HashMap's `new K[capacity]`) when a class with the same name exists | built an array of that class: from 16 elements its fresh slots were not `null` (HashMap.put with a key class named `K` never returned) | plain storage, null-filled, whatever classes exist; also `new T[r][c]` | MYT-635 |
| Deep recursion with the JIT | JIT frames were bounded by a count (256), not bytes: ~4 KB frames overflowed the 1 MB stack from ~250 deep, and the process died with 0xC00000FD and no message (a stream pipeline at the bottom: from depth 200) | the JIT also measures the native stack left; deeper calls, compiles and OSR entries run in the interpreter, whose calls live on the VM's call stack (limit 10000 frames, with its "Stack overflow" error) | MYT-637 |

## Unreleased — follow-ups (MYT-627, MYT-629, MYT-630, MYT-636)

| Area | Before | Now | Story |
|---|---|---|---|
| `x.length` where `x` is a class or interface with a field named `length` | compiled as an array length; failed at run time ("ARRAY_LENGTH: Invalid array type") | reads the field (`this.length`, locals, parameters, globals, inherited fields, value classes, `x?.length`, `rs[i].length`). `Object`- and type-parameter-typed receivers are still array lengths | MYT-627 |
| A lambda of a `.mtcLib` that calls a method, or a consumer's lambda run by library code | after the first call returned, the rest of the lambda ran the other program's instructions; an exe ended silently with exit code 0 | runs in the program that defined it, in both tiers; an interop call that runs off the end of a program is an error ("ran past the end of program") instead of a normal return | MYT-636 |
| Explicit method type arguments of a call through an interface or base-class receiver | bound under the interface's (or base method's) parameter names: an implementation with other names failed ("Type parameter 'A' is not bound"); `<V, K>` for `<K, V>` swapped them | bound by position to the method that runs | MYT-630 |
| Implements-check of a generic interface method | compared type texts by name: `<A> A id(A x)` was rejected for `<T> T id(T x)`, while `<A> m(T x)` with the class's own `T` was accepted | method type parameters matched by position; another number of type parameters is an error, for interface implementations and overrides | MYT-630 |
| `hashCode(this)` inside a class's own `hashCode()` | the inner call was the field hash only when reached through the native, so `x.hashCode()` and `hashCode(x)` differed | always the fields' hash (the hash without that method): `x.hashCode() == hashCode(x)` | MYT-630 |
| `AbstractSet.newEmptySet`, `AbstractList.newEmptyList` and their overrides | public | protected (the bases call them; nothing else may) | MYT-630 |

Process-wide state shared by interpreters (MYT-629), for hosts that run several `ScriptInterpreter`s:

- The instance pool's bucket of a class goes with the class definition; it kept up to 32 pooled instances per class of every interpreter that had ended.
- Lambda functions are named `__lambda_<N>` counted per program: the same source compiles to the same names (and the same `.mtc`) whatever the process compiled before.
- Reflection handles a class by its definition, not its name: `Class::forName("Foo")` in a second interpreter reflected on the first interpreter's `Foo`. An interpreter's teardown and rebuild release its handles.
- An interpreter's teardown unloads the plugins it loaded (another interpreter's load of the same file failed with "already loaded"), and only those.
- The `String` box cache keeps its interned keys, so it hits for text nothing else holds; the JIT keeps one copy of each inlined class name instead of one per inlined call site and compile.
- Documented as process-wide by design: the type-argument map pool (per thread), the random generator of the unseeded `__random_nextInt` / `__random_nextFloat` natives, the debugger's working directory, `GC::shutdown` (process exit only), the bridge-arena reset on plugin unload, `RuntimeFlags::disableStackScopeRelease`, `g_jit_gc_poll_counter`, `g_loopConditionGuardHits`; `StringPool` and `ObjectInstancePool` have no mutex (their comments said they had).

Fixtures (MYT-630): eight cast fixtures that used syntax mType does not have were deleted and one repaired; four generics fixtures were repaired and registered; `nestedLoopBreakContinueLimits` is output-checked with a corrected `.expected`.

## Unreleased — collections and streams (MYT-563, MYT-564)

### Removed names: the breaking release (MYT-583)

Each collection and stream operation now has one name. Scripts that call a removed name stop compiling ("Instance method 'empty' not found in class 'ArrayList'", "Method 'sortedWith' not found in interface 'Stream'"); rename the call as below. The counts are the call sites migrated in this repository (fixtures, examples, docs).

| Removed | Use | Call sites migrated |
|---|---|---|
| `empty()` (every collection and map) | `isEmpty()` | 69 in 30 files |
| `sortWith(Comparator)` (lists) | `sort(Comparator)` | 17 in 9 files |
| `Stream.sortedWith(Comparator)` | `sorted(Comparator)` | 14 in 11 files |
| `Stream.reduceWithIdentity(identity, op)` | `reduce(identity, op)` | 7 in 7 files |
| `List.insert(index, item)` | `add(index, item)` | 9 in 2 files |
| `LinkedList.addAt(index, item)` | `add(index, item)` | 5 in 3 files |
| `List.removeAt(index): bool` | `removeAt(index): T`, the removed element | 25 calls in 11 files reviewed; 4 printed the result and now print the element |

`Map.get` and `Map.put` keep returning `V` (`null` when the key is absent / had no value), as in Java: changing them to `V?` was declined (about 120 `get` and 14 used `put` results would have needed a null check). `getOrDefault` and `containsKey` are the null-free paths.

### Collections and streams, advanced (MYT-564)

- Interfaces may overload a method name by parameter count (MYT-581). A class must implement each overload; the implements-check matches name plus arity, so extra overloads may be declared in any order. Two same-name methods with the same parameter count in one interface are a compile error. An interface with two signatures is still not lambda-assignable.
- Java-shaped overloads (MYT-582): `Stream.sorted(Comparator)`, `Stream.reduce(identity, op)`, `List.add(int index, T item)` beside `add(T item)`.
- `ArrayDeque<T>`; `Deque<T> extends Queue<T>`, so `LinkedList` and `Stack` gained `peek()` / `peekOrNull()` and every deque is a `Queue<T>` (MYT-584).
- `LinkedHashMap<K, V>` and `LinkedHashSet<T>`, insertion-ordered (MYT-585). `Collectors::groupingBy` and `toMap` return a `LinkedHashMap`: groups come in order of first occurrence.
- `PriorityQueue<T>`, a binary heap with `PriorityQueue::natural<U>()` (MYT-586).
- `TreeMap<K, V>` / `TreeSet<T>` (AVL trees) with the `SortedMap` / `SortedSet` interfaces: `firstKey`, `lastKey`, `floorKey`, `ceilingKey`, `lowerKey`, `higherKey` (MYT-587).
- `lib/utils/`: `Lists`, `Sets`, `Maps` (factories `of` / `ofEntries` / `copyOf` / `empty` returning unmodifiable collections, and `unmodifiable` views), `Collections` (`sort`, `binarySearch`, `shuffle`, `min`, `max`, `reverse`, `fill`, `frequency`) and `Arrays` (`asList`, `copyOf`, `copyOfRange`, `fill`, `indexOf`) (MYT-588). `new Random(seed)` is a seeded generator (`nextBelow(bound)`).

| Area | Before | Now | Story |
|---|---|---|---|
| `Json.serialize` of an object whose field (or an array element) holds a function value (lambda) | wrote `null`; the restored object failed on first use | `UnsupportedOperationException` naming the field (`PriorityQueue`, `TreeMap` and `TreeSet` are not serialisable) | MYT-586 |
| Group order of `Collectors::groupingBy` / `toMap` | unspecified (`HashMap`) | order of first occurrence (`LinkedHashMap`) | MYT-585 |
| `xs.add(i, x)` on a `List` | compile error (no 2-argument `add`) | inserts at `i` | MYT-582 |

### Migration table

Behaviour changes of the collections and streams release. The "alias kept" rows were removed by MYT-583 (table above).

| Area | Before | Now | Story |
|---|---|---|---|
| `null` element or key (all six collections) | printed `Error: ...`, returned `null`/`false` (native-store maps and sets: silent) | `IllegalArgumentException` | MYT-571 |
| `first`/`last`/`pop`/`peek`/`dequeue`/`removeFirst`/`removeLast`/`peekFirst`/`peekLast` on empty | returned `null` (`LinkedList` also printed) | `NoSuchElementException`; use the `...OrNull` variants for `null` | MYT-571, MYT-574 |
| `LinkedList.get`/`set`/`removeAt`/`addAt` out of range, `ArrayList.removeAt` out of range | printed and returned `null`/`false` | `IndexOutOfBoundsException` | MYT-571 |
| Iterator `next()` past the end | printed and returned `null`, or threw a raw string | `NoSuchElementException` | MYT-571 |
| `Stack.remove`, `addLast`, `removeLast`; `ArrayQueue.remove` | stubs | implemented | MYT-571 |
| `Stack.enqueue` | pushed on top | adds to the rear (bottom), as `Deque` documents | MYT-571 |
| `Stack.toArray()` | bottom to top | top to bottom (iterator order) | MYT-571 |
| Stream reuse after an intermediate operation | silently read a drained source | `IllegalStateException` | MYT-572 |
| Stream errors (raw strings, `RuntimeException`) | untyped | `IllegalStateException` / `IllegalArgumentException` / `NoSuchElementException` | MYT-572 |
| `limit(-n)`, `skip(-n)`, `null` function arguments | empty stream / no-op / failed at the terminal | `IllegalArgumentException` when called | MYT-572 |
| `sortedWith` | sorted when called (a `peek` before it fired) | sorts on the first pull | MYT-572 |
| Printing a collection | `ClassName@hash` | `[a, b, c]` / `{k=v}`; `equals`/`hashCode` by content | MYT-573 |
| `empty()` | | `isEmpty()` (alias kept) | MYT-574, MYT-575 |
| `sortWith(Comparator)` | | `sort(Comparator)` (alias kept) | MYT-574 |
| `LinkedList.removeAll(T): int` | | `removeEvery(T)`; `removeAll` now takes an `Iterable<T>` | MYT-574 |
| `LinkedList.addAt(int, T)` | | `insert(int, T)` on every `List` (alias kept) | MYT-574 |
| `LinkedList.subList` | returned `LinkedList<T>` | returns `List<T>` (a copy) | MYT-574 |
| A user class implementing `Collection`, `List`, `Queue`, `Deque` or `Map` | | must also implement the new methods; extending `AbstractCollection`/`AbstractList`/`AbstractMap` provides them | MYT-574, MYT-575 |
| `Stream.sorted()` | always threw | natural order; non-`Comparable` elements throw `ClassCastException` | MYT-576 |
| `String.compareTo` | failed (`LT requires numeric operands`) | lexicographic by byte | MYT-576 |
| A script that declares its own `interface Comparable` and imports `lib/primitives` | compiled | collides with the library's `Comparable<T>` ("Interface 'Comparable' expects 1 type arguments"): rename the local interface | MYT-576 |
| `Float.compareTo` with NaN | 0 against anything | NaN after every number, equal to NaN | MYT-576 |
| Sorting | recursive quicksort, unstable, overflowed on ~10000 sorted elements | stable iterative merge sort | MYT-576 |
| `Stream.min` / `max` / `reduce` | returned `T` (`null` when empty) | return `T?`: a method call on the result, or assigning it to a plain `T` variable, needs a `null` check first | MYT-577, MYT-624 |

### Stricter compile-time checks

Code that relied on the old behaviour now fails to compile; the fix is in the last column.

| Area | Before | Now | Fix | Story |
|---|---|---|---|---|
| A nullable value (`T?` variable, field, call result) stored in a non-nullable variable, field or by reassignment | compiled; the `null` surfaced later | compile error "Cannot assign nullable value to non-nullable type" | check for `null` first, or declare the target `T?` | MYT-624 |
| A nullable argument to a non-nullable interface-method parameter (`Predicate<T>.test(x)`, `map(null)` on a `Stream`) | compiled | compile error "Cannot pass nullable value to non-nullable parameter" | check for `null` first | MYT-615 |
| An implementation that returns `T?` where its interface declares `T`, or takes `T` where the interface declares `T?` | compiled | compile error naming the method and the interface | match the interface's nullability (returning `T` for a declared `T?`, and taking `T?` for a declared `T`, stay allowed) | MYT-596 |
| Explicit type arguments on an interface-typed receiver (`shape.convert<Int, Int>(x)`) | not counted and not bound | counted ("expects N type argument(s)", "is not generic") and bound for the call | pass the declared number | MYT-597 |
| Two different interfaces with one name (same file or through imports) | the first one won silently | "Duplicate interface declaration"; an identical redeclaration and a diamond import of one file are accepted | rename one | MYT-598 |
| A call to a pre-compiled library class's method (`.mtcLib`): wrong argument class or count, a nullable argument, a static method's result assigned to the wrong class | compiled | checked like a call to a source class | fix the call | MYT-613 |
| `return value;` in a `void` function or method, or in a constructor | compiled | compile error | declare the return type, or use a bare `return;` | MYT-613 |
| For-each over a source typed by a type parameter | "class definition not found" | iterates when the parameter is bound to an Iterable (`T extends Iterable<Int>`); a clear error otherwise | add the bound | MYT-620 |
| A value-class method that assigns a field of `this`, called on a `final` variable or on a value object in a `final` field (`c.bump()`, `w.inner.bump()`) | compiled; the call ran on a copy and the change was dropped | compile error "Cannot call 'bump' on final variable 'c'" / "on final field 'kept'" | call it on a variable that is not final | MYT-631 |
| A field store through a value object held in a `final` field (`box.fixed.n = 5`) | compiled; the store went through with the inline cache on, and raised "Cannot assign to final field" at run time with `--no-jit` | compile error "Cannot modify a field of final field 'fixed'" | build the value in a local and assign the field once | MYT-631 |

### Value classes: a method that changes `this` changes the variable

A method of a value class that assigns a field of `this` used to run on a copy that was dropped, so `c.bump()` changed nothing the caller could see. The changed value is now stored back where the receiver came from, as `p.x = v` is and as C# does for a struct (MYT-631, MYT-613).

| Receiver | Before | Now |
|---|---|---|
| A local, a top-level variable, a static field (`total.bump()`, `Registry::total.bump()`) | unchanged after the call | holds the changed value |
| A field, through any chain of value-class fields (`h.c.bump()`, `p.a.bump()`, `this.c.bump()`) | unchanged | the field holds the changed value |
| An array element (`xs[i].bump()`, `ws[i].inner.bump()`); array and index are evaluated once | unchanged | the element holds the changed value |
| A variable captured by a lambda | unchanged | changed; the call counts as an assignment for the capture rules of MYT-612 |
| A parameter or a for-each variable | unchanged | holds the changed value; it is a copy of what was passed or iterated, which keeps its value |
| A call result or `new` (`make().bump()`, `list.get(0).bump()`), a field read through `?.` | a copy | still a copy: the change is dropped |
| A variable of an interface type, `Object` or a type parameter that holds a value object | a copy | still a copy (see `docs/limitations.md`) |

The compiler decides per method: one that only reads `this` is called as before and costs nothing extra. A method counts as changing `this` when it assigns a field (also through a lambda it creates), calls such a method on `this`, or calls one on a field that holds a value object. Code that relied on the dropped change (a counter that always returned 1) now sees the counter count.

### Additions

- Collections: `forEach`, `removeIf`, `addRange`, `containsAll`, `removeAll`, `retainAll`, `stream()` on `Collection`; `insert`, `subList`, `sort`, `firstOrNull`, `lastOrNull` on `List`; `peekOrNull`, `peekFirstOrNull`, `peekLastOrNull`; `ArrayList(int initialCapacity)`; abstract bases `AbstractCollection`, `AbstractList`, `AbstractSet`, `AbstractMap`.
- Maps: `getOrDefault`, `putIfAbsent`, `computeIfAbsent`, `computeIfPresent`, `merge`, `forEachEntry`, `keys()`, `values()`, `entries()`; `BiConsumer`.
- Ordering: `Int`/`Float`/`String`/`Bool` implement `Comparable`; `Comparators`.
- Streams: `findFirst`, `fold`, `minBy`, `maxBy`, `sumInt`, `sumFloat`, `average`, `joinToString`, `collect` with `Collector`/`Collectors`, `takeWhile`, `dropWhile`, `distinctBy`, `sortedBy`, `zip`, `chunk`, `iterator()`, `Streams::concat`/`iterate`/`generate`; `distinct` compares with `equals`/`hashCode`.
- Exceptions: `NoSuchElementException`, `IllegalStateException`, `UnsupportedOperationException`.

### Engine fixes found by this work

- A class with a generic parent (`ArrayList extends AbstractList<T>`, `GChild<T> extends GBase<T>`) lost its parent when loaded from `.mtc` or a `.mtcLib`: every inherited method was "not found" / "has no bytecode". Both loaders now link by the parent's base name and restore its type arguments (MYT-592).
- `mType --run-cached file.mtc --no-jit` (either order) lexed the bytecode file as a script; `--run-cached` now takes `--no-jit` (MYT-592).
- A `finally` block that calls a method kept or lost its pending exception depending on code layout; it now always rethrows it in its own frame (MYT-572).
- JIT: `a < b && x` with a boxed right operand returned a stale value after tier-up (MYT-572).
- The cycle collector freed live objects referenced from two fields through one Value bridge, such as doubly linked nodes (MYT-573).
- A value of an interface type now widens to `Object` (MYT-573).
- Field access no longer slows with each superclass (MYT-573).
- The JIT now compiles functions that contain `throw` (MYT-625). Before, any such function stayed in the interpreter, and the fail-loud collections put a `throw` into most hot library methods (`list_iface_iteration_hot` ran 2× slower under the JIT). Loop OSR still leaves loops that contain `throw` to the interpreter.
- The bytecode peephole pass is no longer quadratic in program size, which cuts the compile time of large import closures.
- Peephole jump threading no longer walks a jump cycle for the whole program length when the cycle doesn't pass through its start. Native functions' metadata had uninitialized instruction counts, which made that walk happen on some runs and not others. A script importing `ArrayList` now compiles in ~98 ms cold instead of 90–160 ms.
- Startup: a script importing `ArrayList` now runs in ~57 ms cold, down from ~96 ms (MYT-626). Import paths are resolved once per compile instead of once per mention, and the bytecode optimizer no longer re-keys every source location, rebuilds its jump-target set or re-sorts the function table after each rewrite. The compiled bytecode is unchanged.
- JIT: a compiled loop no longer calls a helper at the head of every iteration to ask whether an exception is pending; it reads the flag inline. Loops of plain arithmetic run two to three times faster (`int_only_arith_hot` 40 → 18 ms, `arithmetic_tight_loop` 85 → 31 ms), and their timing no longer shifts between builds with where the linker put that helper (MYT-613).
- A lambda's write to a captured local is no longer lost when another lambda is created later in the same function, and a lambda nested in a lambda writes the variable its parent captured (MYT-622).
- A `protected` method overridden in a subclass can be called from the base class that declares it (MYT-623).
- A `null` operand of a box intrinsic (`Int.getValue()`, `a.add(null)`, ...) and a method call on a `null` interface-typed receiver raise a located `NullPointerException` in both tiers. JIT-compiled `Bool` and `String` intrinsics used to read `null` as `false` / `""` (MYT-615, MYT-616).
- The default `equals` / `hashCode` of a class compare a field holding a box by its value and a value object by its fields; an array field compares by identity. Such a class now works as a `HashMap` / `HashSet` key (MYT-621).
- The native `hashCode(x)` calls a `hashCode()` the object's class declares, so the `hashCode()` of a collection depends on its elements' own `hashCode()` (MYT-620, MYT-621).
- A method inherited from a generic base class and called on a subclass receiver gets its arguments boxed and checked like a call on the base (MYT-620).
- JIT: a method that creates `new Box<T>()` with its own type parameter is no longer inlined; the inlined copy recorded the caller's `T`, so `isClassOf Box<Int>` on the result was wrong after tier-up (MYT-621).
- A `HashMap` / `HashSet` on the native store iterates in the order of the script implementation for the same keys: it grows after an insert, not before a lookup, and a capacity argument of 0 or less gives 4 slots. `-0.0` and `0.0` are two `Float` keys in both (MYT-621).
- A value class can be a for-each source (`GET_ITERATOR` took object instances only), and for-each over `this.method()` returning `X<T>` inside a generic class compiles (MYT-620).
- A lambda captures only the variables it names. It used to capture every local in scope, which cost operands (the cap is 255) and copies in large functions (MYT-613).
- Type inference of a long operator chain (`a + b + c + ...`) was exponential in its length: 24 terms took 30 s to compile.
- Several interpreters in one process (MYT-613): each live interpreter contributes its own roots to a collection (the newest one used to replace the others, and stayed registered after its destruction); the `Int` / `Bool` / `Float` / `String` box caches no longer hand an interpreter boxes of another interpreter's classes; destroying an interpreter closes its own sockets and servers, not every one in the process.
- A host that registers classes without running the script (`ScriptInterpreter::parseAndRegisterClasses`) now gets the members the optimizer synthesizes (structural `equals` / `hashCode`, Lombok-style members), as a run of the same script does (MYT-621).
- The bytecode peephole pass asked a jump-target analysis made once per pass. After a rewrite that shortened the program, the offsets it had gathered were off by that amount, so a `PUSH_NULL; POP` pair could be removed although a jump landed on the `POP` (the join of a safe call `x?.m()` used as a statement): the call's result stayed on the stack. The pass now asks the program as it is, and reaches its fixed point in two rounds where it took six: the `ArrayList` script above runs in ~50 ms cold (MYT-628).
- A peephole rewrite inside a lambda body, or inside a method of a class imported under an alias, shortened the recorded extent of only one of the functions that contain it. The other's extent ran past its last instruction, and jump threading took the code behind it for part of that function and left a chain of jumps unthreaded. Every containing function is shortened now (MYT-628).
- A field store on a value object in a static field named without its class (`total.n = 7` inside the class) is written back, like `Registry::total.n = 7` (MYT-631).
- The script's top-level frame reserves its local slots when the program starts, as a function frame does. They used to appear as each declaration ran (MYT-631).

### Bytecode format

- `.mtc` / `.mtcLib` format version 18 (was 16). Version 17: method and interface-method signatures record which parameters are nullable. Version 18: a method records whether it changes `this` (MYT-631), so code compiled against a library's stubs writes a value-class receiver back as code compiled from source does. Files of another version are rejected; recompile them. The launcher stubs must come from the same build.
- New opcode `VALUE_TO_OBJECT` (the reverse of `OBJECT_TO_VALUE`), emitted around a value-class method call that changes `this`.
- Source locations are written in instruction order (they used to follow a hash table's order). The reader accepts either.

## v1.1.0

### Language and Runtime

- Stable-core release of the mType programming language: a statically typed, class-based language with interfaces, generics, pattern matching, nullable types, and value classes.
- Bytecode compilation and stack-based VM execution replace the older tree-walking runtime model.
- Optional x86-64 JIT support via AsmJit for hot-path execution, with `--no-jit` available for diagnostics and regression testing.
- Async / await support through `Promise<T>` and the VM event loop.
- Runtime reflection, annotations, and FFN native bindings for C++ integration.

### Build and Project Tooling

- `.mtproj` project files support include/exclude patterns, output paths, import search paths, aliases, and dependencies.
- `.mtworkspace` files support multi-project workspace builds.
- `.mtc` bytecode output is available with `mType --compile`.
- `.mtcLib` library packaging is available with `mType --build --lib`.
- Native executable builds are available with `mType --build --exe`, using the `mtype-launcher` binary to embed bytecode.
- GUI/windowed executable builds are supported with `mType --build --exe --gui`.

### Package Management

- Added `mtpm`, the mType package manager CLI.
- Package dependencies can be declared in `.mtproj` and installed into `mt_modules/`.
- Git-based package sources are supported through `github:owner/repo` shorthand or full git URLs.
- Package manifests use `mtpkg.json`, with support for package name, version, source directory, optional `.mtcLib` path, and dependency metadata.
- Local package publishing is available with `mtpm publish`; `MTYPE_REGISTRY` can override the local registry location.
- A central public package registry is not included in this release and remains planned future work.

### Developer Tooling

- Standalone C++ language server with completion, hover, diagnostics, references, semantic tokens, formatting, code actions, code lens, signature help, and path completion.
- VS Code extension source with LSP integration, debugger support, syntax highlighting, themes, formatting, run commands, and package-manager commands.
- Java mType editor repository linked from the README: https://github.com/matan45/mtype-code-editor.

### Standard Library and Tests

- Standard library coverage for core primitives, collections, streams, exceptions, math, networking, JSON, reflection, and testing.
- Built-in `mtest` framework for language-level tests.
- Large fixture suite covering language features, runtime behavior, package management, libraries, native bindings, and executable builds.

### Distribution and Known Limitations

- Prebuilt release archives are distributed through GitHub Releases.
- Marketplace publishing, MSI/Homebrew/apt/winget/Chocolatey/Scoop installers, and a central package registry are outside the v1.1.0 release scope.
- Advanced limitations are documented in `docs/limitations.md`.
