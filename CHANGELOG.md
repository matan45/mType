# Changelog

This file summarizes user-visible changes for mType releases.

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
