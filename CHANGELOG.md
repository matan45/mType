# Changelog

This file summarizes user-visible changes for mType releases.

## Unreleased — an async function waits on its own (MYT-689 to MYT-700)

| Area | Before | Now | Story |
|---|---|---|---|
| An `await` that has to wait (breaking) | The caller of the async function waited too, and so did everything above it: two calls of 100 ms each took 200 ms | Only the function that awaits waits. Its caller gets the promise at once and goes on, so calls overlap: the two take 100 ms. The function goes on later with its own variables, with the values of the expression it was in, and with its `catch` and `finally` | MYT-690, MYT-692, MYT-693 |
| Async functions called by reflection, a host, a library, a server or the top-level code | Each had its own way of waiting. Behind `Method.invoke` the function could go on with a wrong variable or not at all | One way for all. `Method.invoke` gives the promise of the call as soon as it waits | MYT-691, MYT-695, MYT-716 |
| The order in which waiting code goes on | Settling a promise ran the waiting code inside of it, in the middle of other code | Settling runs nothing. Who waited goes on after the code that runs now, in the order in which they began to wait, and before the next timer. An `await` of a promise that is settled already goes on at once, as before | MYT-689 |
| An exception that waits for a `finally`, and rejections at the same time | Kept in one place for the whole program | Belong to their function: two that fail together get their own exception, and no other code sees one while its function waits | MYT-692 |
| How long a program runs (breaking) | It was ended after 10 seconds or 10,000 rounds of the event loop, without a message and with exit code 0 | It runs as long as there is work: code that is ready, timers, expected answers of the network, or a server that listens, until `stop()` | MYT-696 |
| An `await` that nothing can end (breaking) | The program ended without a message and with exit code 0 | It ends with "await would never end: nothing is left to run that could settle the promise", names every function that waits and its line, and has exit code 1. A `catch` does not take it | MYT-683, MYT-696 |
| A failed async call that nobody awaits (breaking) | Was lost. A failed handler of a server was printed, and the server went on | Reported as an uncaught exception, with its type, place and calls, as soon as the code that is ready has run. The program ends with exit code 1. While the program's own code waits in `blockOn`, it may still handle it | MYT-698 |
| What caused an exception (`new RuntimeException("not saved", e)`) | The report of an uncaught exception left it out. Only a `catch` could ask with `getCause()` | The report has a line for each, the nearest first, after the calls: `caused by IllegalStateException: disk full (thrown at Store.mt:7:43)`. The exception behind an `InvocationTargetException` is shown the same way. Of more than 20 it has the nearest ones and the first of all | MYT-698 |
| A division by zero, an endless recursion and other errors of the run time in an async function | Ended the program, also when the caller had a `catch` around its `await` | Reject the promise: the `catch` gets a `RuntimeException`. Without one the original error is reported | MYT-690 |
| Async work that is started where no `await` is written: in an imported library, by `delay(...)` or a server in a program without an `await`, in an executable | Failed with "Cannot suspend - no current task", or was never done | Done. Every way to run a program runs what it has started to the end: a script, a `.mtc`, an executable, also its async `main` | MYT-697 |
| An async call in a static initializer (breaking) | `loadLibrary` and the start of the program waited for it | They do not. An initializer that needs the result waits with `blockOn(...)` | MYT-690 |
| `delay` of more than 2,147,483,647 ms | Was over at once, or at a wrong time | Waits that long | MYT-689 |
| Stack traces and the debugger after an `await` | Showed the code that happened to run below | Show the functions that await the call, and where it was made. A step over an `await` goes on in the same function; until then only breakpoints stop | MYT-693 |
| Memory | A function that waits for a promise nobody settles was never freed | The collector frees it, with all it holds, when nothing can settle the promise any more | MYT-690 |
| Objects in a cycle that compiled code, a host or reflection made | Were never freed: a hot loop that makes 1.2 million pairs which refer to each other took 1.9 GB. In the interpreter too, an object that got the memory of a freed one was sometimes not seen by the collector | The collector frees them, whoever made them: the same loop takes 14 MB | MYT-746 |
| Lambdas in a cycle: an object that has a lambda in a field which uses the object, a lambda that calls itself through a variable, two lambdas of one call, a call that waits for ever and has one | Were never freed: 300,000 objects with `this.reader = () -> this.n` took 575 MB. Without the JIT, a function that keeps a lambda in a local variable left about 1 KB behind at every call | The collector frees them: the same program takes 12 MB. A lambda that an array or an `ArrayList` of its own object holds is still not freed | MYT-746 |
| A program with many objects in use, such as a list that grows to 200,000 nodes | The collector walked through all of them again and again: 40 seconds, and more than two minutes in the interpreter. Beyond 100,000 candidates it forgot some, and the garbage they stood for stayed | A collection waits until the number of objects has grown by half, and looks at the newest candidate first: less than a second. It forgets none. With a million objects in use a single collection takes longer than before (about 0.24 instead of 0.17 seconds), and there are a third as many | MYT-746 |
| Objects in a cycle that are made in calls from native code: a host that calls a method in every frame, `Method.invoke`, the handler of a server, a `toString()` in a text | Were not freed while only such calls ran: with `--no-jit` never, and with the JIT only by a compiled loop that ran long enough. Such a program took more memory with every frame | The collector runs in these calls as in any other code, also when each of them is short. A host may see a pause of some milliseconds in one of its calls now, as a script does | MYT-400 |
| Hot code with an `await` that has to wait | Ran in the interpreter from then on, and so did everything that called it | Stays compiled. The call that waits goes on in the interpreter, a hot loop in it goes back to compiled code, and the next call runs compiled. `--jit-stats` counts such calls as `Suspended at an await` | MYT-694 |
| An async function that calls itself | Its calls of itself ran in the interpreter, also when it was compiled | Run compiled, as other calls do: a recursive async function takes about 40 % less time | MYT-694 |
| Hosts (breaking) | `ScriptAPI` queued an async call and gave a promise of its own. `EventLoop` had tasks with priorities | The call starts at once, and its own promise is returned when it has to wait. It goes on when the host runs `EventLoop::run()` or `tick()`. `run()` says why it ended. `VirtualMachine::setRejectionHandler` hears of failures nobody handled, and the program goes on then. `setProgramBudget` limits how long a program may run. `EventLoop::keepAlive()` keeps the loop running for a resource of the host. `AsyncPromiseValue` is another name of `PromiseValue` now, without `then`, `catch_` and `rejectWithException`: use `addReaction` and `reject`. `scheduleTask` and `scheduleDelayedTask` are gone: use `enqueueJob` and `addTimer` | MYT-689, MYT-696, MYT-698, MYT-700 |

What to do when upgrading:

* Write `await` in front of a call if the next line needs it to be done: `save(); print("saved");` prints before the file is saved. In code that is not async, write `blockOn(save());`.
* Fields, arrays and global variables may change during an `await`, because other code runs then. Read them again after it.
* Put `try { await call(); } catch (...) { }` around an async call whose failure does not matter. A call that is not awaited ends the program when it fails.
* Keep a promise only if it is awaited before the code waits for something else. One that fails in between is reported, as in Node.js.
* Call `stop()` of a server when the program should end.
* Hosts run or tick the event loop after an async call. A host without the event loop sees such a call stop at its first wait.

## Unreleased — `await` and `blockOn` (MYT-699)

| Area | Before | Now | Story |
|---|---|---|---|
| `await` in a method, a static method, the arguments of `super(...)`, the initializer of a field or a lambda that are not async (breaking) | Accepted, and the whole program waited there. A plain function and a constructor were refused | Compile error (MT-E0008) that says what is not async: write `function async`, `async` in front of the lambda, or wait with `blockOn(promise)`. The top level may await as before, also in its loops and blocks | MYT-699 |
| `blockOn(promise)` | Not there | Built in, without an import. Waits for a promise in code that is not async and gives its value, typed as `await` does, or throws its rejection. Everything else goes on during the wait. A wait that nothing can end throws an `IllegalStateException`, which `catch` and `finally` see | MYT-699 |
| `Http.get`, `post`, `put`, `delete`, `HttpRequest.send` and `connect`, `send`, `receive` of `TcpSocket` | Awaited in methods that are not async | Wait with `blockOn`. Calls stay as they are | MYT-699 |
| `await` of a number, a text, an array or an object that is no promise (breaking) | Ended the program when the line ran: "await can only be used on Promise values" | Compile error: "The operand of 'await' must be a Promise, not int". An `Object` or a type parameter may hold a promise, so it is still checked at run time | MYT-699 |
| `print(await delay(1))` and other uses of the `await` of a `Promise<void>` as a value (breaking) | Gave `null`, or "cannot assign object to int" | Compile error: "Cannot use the result of 'await delay()' as a value: it returns void" | MYT-699 |
| Arguments of the built-in functions, such as `delay("x")`, `delay(3.7)`, `strLength(5)` or `sqrt()` (breaking) | Checked when the call ran, by an error that no `catch` takes | Checked by the compiler, as for any function: "Function 'delay' parameter 1 expects int but got string". An `int` fits a `float`, and a box fits its primitive type, as before; a `T` or an `Object` needs a cast | MYT-699 |
| A generic call with an argument of another shape, such as `open("x")` for `<T> open(Box<T> box)` | "Cannot infer type parameter(s) 'T'" | Names the argument: "Function 'open' parameter 1 expects Box<T> but got string" | MYT-699 |
| A generic function that returns `T` where `T` is `void`, used as a value (breaking) | `int x = first(done());` compiled and gave `null` | Compile error, as for generic methods | MYT-699 |
| A `.mtc`, `.mtcLib` or exe of an earlier compiler with an `await` in a method that is not async (breaking) | Ran | Refused when it is loaded: "... (AWAIT) is in a function that is not async. Compile it again." Other files stay valid, the format is still 23 | MYT-699 |
| `main` of an `@EntryPoint` class | `public static function main(string[] args): void` only | Also `public static function async main(string[] args): Promise<void>`, which may use `await` | MYT-699 |
| `main` of an `@EntryPoint` class with a parameter of another type, such as `main(int n)`, `main(String[] args)` or `main(Object args)` (breaking) | Compiled. The program got the array of the command line under that type: `main(int n)` printed `[12, ab]` for `n` | Compile error, as for a missing `main`. A `.mtc` or `.mtcLib` with such a class is refused when it is loaded. Write `main(string[] args)`; another `main` may stand beside it | MYT-699 |
| An async method of a value class that changes `this` after an `await`, or in a loop that has one (breaking): a field, a field of a value object in it, or by a method that does so | Compiled. The caller gets the value object back at the first wait, so such a change is lost | Compile error that names the field or the method. Changes before the first `await` are kept, and what is reached through an object or an array may still change | MYT-699 |
| Hosts | | `VirtualMachine::setBlockOnEnabled(false)` forbids `blockOn` to wait, for a host that calls into scripts from its frame loop. A settled promise still gives its value, a pending one throws an `IllegalStateException` | MYT-699 |
| Editor | `await x` had no type, `int` was described as 32 bits wide | Reports every misplaced `await` of a file and goes on working in it, also the `await` of a value that is no promise and an argument of `blockOn` that is none, and the lost changes of a value object. Knows the type of `await x` and `blockOn(x)`, and describes `delay` and `blockOn` | MYT-699 |
| An `@EntryPoint` class that is abstract or has no fitting `main`, in the editor | Only the compiler said so | Reported while you type, at the annotation, with the compiler's text. Signature help and hover of a method say `async`, as they did for a function | MYT-699 |

What to do when upgrading:

* "'await' can only be used inside async functions or at the top level": make the method `function async` and return a `Promise`, if its callers can await it. Otherwise write `blockOn(...)` in place of `await ...`.
* `main(string[] args)` that is not async waits with `blockOn(...)`.
* Update copies of `net/Http.mt`, `net/HttpRequest.mt` and `net/TcpSocket.mt`: the old ones no longer compile.
* Cast an `Object` to `Promise<X>` before `blockOn`.
* "... the caller gets the value object back at the first wait, so the change would be lost": change the field before the first `await`, or return a new value and write `counter = await counter.next();`.
* `await delay(0)` is the way to let everything else that is ready run once.

## Unreleased — what to do when upgrading (MYT-747 to MYT-757)

The sections below, up to "what to do when upgrading (MYT-737 to MYT-745)", belong together. Before using this version:

* **Recompile** `.mtc` and `.mtcLib` files and rebuild exes: the bytecode format is 23. Files of format 22 and older are refused, and so are files that an earlier build of this unreleased version wrote.
* **Update copies of the standard library.** Old copies no longer compile: `String.mt` orders two texts with `<`, and `HashMapEntryIterator.mt` and `HashMapValueIterator.mt` throw a text.
* **Expect new compile errors** where the program failed at run time, or gave a wrong result, before. The most frequent ones:
  * a type name that does not exist, wherever a type is written: a missing import in most cases
  * the call of a `void` function used as a value
  * `null` in an element of a class array: declare the array as `Apple?[]`
  * a value that may be `null` after a branch, a loop, a `try` or another part of the same expression, and an array that may be `null` used without a check
  * `throw` of something that is no exception, or that may be `null`
  * counting with an `Object` or a `T`, and `<`, `-`, `*` and the like on something that is no number: cast first
  * a value of a fixed type where generic code asks for a `T`, a generic call that does not say its type arguments, and a type argument that breaks a bound
  * an argument of `new K<>(...)` that does not fit the type the object is used as
  * an ambiguous call, two overloads that differ only in `?`, `@Override` on a private method of the parent
  * errors in code that never runs, such as the statements behind a `return`
  * `import lib` of a package the project does not name, and a `<Package>` whose version the library file does not have
* **Behaviour that changed without an error:**
  * a call runs the method the compiler checked, or the one that overrides it. A method without `public` or `protected` is private and is not overridden
  * a static call chooses its overload by the types of the variables, not of the values
  * `remove(x)` on a `List<Int>` takes an `Int` for the element and an `int` for the index
  * reading an element of a class array that was never set throws a `NullPointerException`
  * a for-each closes its iterator also when the body, `hasNext()` or `next()` throws
  * more errors of a running program are exceptions, so a `catch (Exception e)` around such code takes them now
  * a value whose type nothing names, such as an element after `stream.map(x -> x)`, is checked where an `int`, `float`, `bool` or `string` is needed: a `ClassCastException` instead of a wrong number
  * `5 / 0` written with literals fails as it does with variables
  * `mType --build` writes a `.mtc` only for files that a run can start with, and an executable no longer loads every library that lies in its `libs` folder
* **Hosts and plugins:** the name of a function or method that has several overloads needs its parameter types, as in `"update/float"`.

## Unreleased — the method that a call runs (MYT-750)

| Area | Before | Now | Story |
|---|---|---|---|
| A call through a variable of a parent type or an interface, when the class of the object declares another method of that name | Could run the other method, because only its name, its types as text or the number of its arguments were compared: `put(T x)` of `Leaf<T> extends Bag<Apple>` ran in place of `put(Apple x)`, and `f(int)` in place of the `f(string)` of the interface | Runs the method the compiler checked, or the one that overrides it. **Behaviour change** | MYT-750 |
| A method without `public` or `protected` in the parent, declared again in a subclass (breaking) | Counted as overridden: a call in the parent ran the subclass's method or ended with "Cannot access private method" | A private method is not inherited, as in Java: the parent calls its own. `@Override` on the subclass's method is a compile error: "'f' of 'Base' is private; declare it public or protected" | MYT-750 |
| `@Override` on a method of an interface (breaking) | Accepted when the interface has a method of that name with as many parameters | The parameter types must be those of the interface's method | MYT-750 |
| Implementing an interface method (breaking) | Only the first method of the class with that many parameters was compared. A class could be refused although a second one fitted, and a program could compile and fail when it ran | Every overload is looked at. The class needs one with the parameter types of the interface | MYT-750 |
| `class X implements Mark<A>, Mark<B>` (breaking) | Accepted, and calls failed or ran the wrong method | Compile error, also when a parent class or interface brings one of them, and in the editor | MYT-750 |
| An interface that inherits two methods with one name and as many parameters, but other types (breaking) | Accepted; only two methods written in the same interface were refused | Compile error | MYT-750 |
| An argument that may be `null` with several overloads | The choice did not look at it: `f(A)` was chosen beside `f(Object?)` and then refused with "Cannot pass nullable value" | Only parameters that take `null` fit. When none does, the error names the argument: "argument 1 may be null, and no overload takes null there" | MYT-750 |
| `f(A a)` and `f(A? a)` in one class, also `f(A[] a)` and `f(A?[] a)` (breaking) | Accepted for methods, an error for functions | "has already been declared" for both | MYT-750, MYT-749 |
| Two constructors with the same parameter types, `K(A a)` and `K(A? a)` included (breaking) | Accepted; `new K(...)` was "ambiguous", or ran the second one | "has already been declared" at the second one | MYT-750 |
| Overloads with a type parameter of the class (breaking) | Ranked last, whatever it stands for: `remove(new Int(3))` on an `L<Int>` ran `remove(int index)` instead of `remove(T item)`, and `put(Object)` ran instead of `put(T)` | `T` counts as the type it is bound to, so `remove(T)` takes an `Int` and `remove(int)` an `int` | MYT-750 |
| Private and protected overloads, constructors included | The best fitting one was chosen and then refused with "Cannot access private method" | One that the caller may not access counts only when no other fits | MYT-750 |
| `isClassOf` as an argument | Its type was not known: `f(x isClassOf A)` was ambiguous or ran a wrong overload | It is a `bool` | MYT-750 |
| An argument of a type parameter with a bound | `f(t)` with `T extends Fruit` did not fit `f(Fruit)` when there were several overloads | Fits | MYT-750 |
| A class that a library declares with other names for its type parameters, or whose method moved to a parent class since the program was compiled | The call was looked up by its text, then by the number of its arguments, so it could run a method with other types | Finds the same method, or ends with "Instance method not found" | MYT-750 |
| Editor: a method that overrides one without `@Override` (`MT-W2002`) | Only the compiler warned | The editor warns too, and marks the choice of overloads and the errors above as the compiler does | MYT-750 |
| `Method.invoke` and `Proxy` with a method of an interface | When the class has several methods of that name and count, the first one ran: `put(int)` for the interface's `put(Apple)`. A proxy forwarded to it too | The method with the parameter types of the interface runs. **Behaviour change** | MYT-750 |
| `a.equals(b)` where `a` is an `Object` or a `T` (a `HashMap` comparing keys) and the class has `equals(Point)` and `equals(Object)` | Whichever was written first ran | `equals(Object)` runs. A class with `equals(Point)` alone runs that for a `Point`, as before. **Behaviour change** | MYT-750 |
| Static methods with overloads | A call looked for the overload that is named like the types of the values, not of the variables: `C::f(o)` with an `Object o` that holds an `A` ran `f(A)`. The next call at that place then ran it for a `B` as well | Runs the overload that the compiler chose, `f(Object)`. **Behaviour change** | MYT-750 |
| A public static method beside a private one with as many parameters | "Cannot access private method", in both tiers, also when the public one was called | Runs | MYT-750 |
| Three or more overloads, or constructors, of which two fit equally well (breaking) | Not reported when a third one fits better than one of the two, depending on the order they are written in; one of them ran | "ambiguous call to 'f'", in every order | MYT-750 |
| `static function name()` as the implementation of an interface's `name()` (breaking) | Compiled, and a call through the interface failed when it ran | Compile error: "Method 'name' in class 'Apple' must not be static when implementing interface 'Named'" | MYT-750 |
| `new Holder(numbers)` for a `constructor(Object o)` | An array was refused, though a method with an `Object` parameter takes it | Works | MYT-750 |
| A value object whose method is called in a loop, when a lambda further down in the loop changes the variable | The call worked on the value from before its arguments | Works on the value the lambda left | MYT-750 |
| A static method of the class called without its name (`area(1, 2)`) with a wrong number of arguments (breaking) | Compiled; failed when the call ran | Compile error at the call | MYT-750 |
| `near(Dog other)` before `near()` in class `Dog`, also `meet(Dog, int)` before `meet(int)` | "duplicate method signature: 'near()'"; the other order compiled | Both orders compile | MYT-750 |
| Hosts and plugins: `callFunction`, `callMethod`, `callStaticMethod` (breaking) | With several overloads of one count, `callFunction("scale")` ran the last one and the others the first one, whatever the arguments | The name alone is an error that lists them: "Method name 'put' is ambiguous: class 'Bag' has 'put/int', 'put/Apple'. Give the parameter types with the name". `callMethod(bag, "put/Apple", ...)` names one. A function called with a wrong number of arguments is an error | MYT-750 |
| Hosts: `createObject` (breaking) | Of two constructors that fit equally well, as `null` does for an `Apple?` and a `Bag?`, the first one ran | An error that names both; `createObject("Crate/Bag", ...)` names one | MYT-750 |
| Executables whose class has another method called `main` | Could start with the other one | Start with `main(string[])` | MYT-750 |
| A TCP server with a consumer that has another `accept` | Could hand the connection to the other one | Calls `accept(TcpSocket)` | MYT-750 |
| Editor: a private method that implements an interface's method | No error | Reported, as by the compiler | MYT-750 |
| Rebuilding a script in a running host (`resetForRebuild`) | Could crash, rarely: the caches of compiled code looked at classes that were freed | Fixed | MYT-745 |
| Static methods of a library with a parameter that takes null (`show(K? k)`, `all(K?[] ks)`) (breaking) | The arguments were neither checked nor converted: `K::half(null, 3)` with `half(K? k, float x)` failed, `K::kind(new Int(3))` compiled | Checked and converted as in one file. A call with wrong arguments is a compile error now | MYT-750 |
| Two methods of a class that differ in a `?` inside a type argument only, `f(Box<K> b)` and `f(Box<K?> b)` (breaking) | With a nullable parameter beside it the first one ran. An override of one of them ran for both, had to have the return type of the first one, and implemented both when they are abstract | Each call runs the one the compiler chose, each has its own override, and a class that implements only one of two abstract ones is an error. **Behaviour change** | MYT-750 |
| A static method `f(K? k)` in a class whose parent has a static `f(K k)`, or the reverse | Both were candidates: `Child::f(new K())` ran the one of the parent | The one of the class hides the one of its parent. **Behaviour change** | MYT-750 |
| A program that runs with a newer version of its library, which has a `?` more or less inside a type argument (`Box<K>`, `Box<K?>`) or in `K[]` | Instance methods were found; static methods, functions and constructors were not ("Static method not found") | All are found | MYT-750 |
| Overloads with a bound (`<T extends Animal> f(T a, int b)` beside `<T> f(T a, float b)`), for functions, methods, static methods | `f(rock, 2)` was refused: "Type argument 'Rock' of function 'f' does not satisfy 'T extends Animal'", though the other overload fits; two overloads could tie because of one that the call cannot use | An overload whose bounds the arguments or the written type arguments break is no candidate. When none is left: "no matching overload for call to 'f' ...", with the reason for each; the text about the bound stays when only one overload takes so many arguments | MYT-750 |
| The same for constructors of a generic class, called with `new Pair<>(...)` (breaking) | The bounds were not asked: `Pair<Dog, Rock> p = new Pair<>(rock, 2)` ran the constructor for `T extends Animal` | Runs the one that fits. `new Pair<>(rock, 2)` is a compile error when the class has several constructors with two parameters and none can take a `Rock`. **Behaviour change** | MYT-750 |
| Written type arguments of a static call: `K::s<Rock>(null)` with `<T extends Animal> s(T? a)` (breaking) | Compiled, though Rock is no Animal | Compile error, as for functions and methods | MYT-750 |

What to do when upgrading:

* "'f' of 'Base' is private": write `public` or `protected` in front of the parent's method. Without `@Override` there is no error, but the parent now calls its own method: look for methods without a modifier that a subclass declares again.
* A call `list.remove(x)` where `x` is an `Int` and the class has `remove(int index)` and `remove(T item)` now removes the item. Write `list.remove(x.getValue())` for the index.
* Keep one of `f(A)` and `f(A?)`; the second one takes everything the first one does.
* "ambiguous call to ...": cast an argument, or give the overload that you mean the more exact parameter types.
* "must not be static": remove `static`, or `implements`.
* "must implement all abstract methods: read(Box<K>)" beside a `read(Box<K?>)`: add the second method.
* Hosts: where a script has several functions or methods with one name and count, add the parameter types to the name: `"update/float"`.
* "Type argument 'Rock' ... does not satisfy 'T extends Animal'" at a static call: write a type argument within the bound.
* A static call with an argument typed `Object` or as a parent class now runs the overload for that type. Cast the argument to run the one for its class.

## Unreleased — type parameters are types, calls find their type arguments, bounds are checked (MYT-752, MYT-43)

| Area | Before | Now | Story |
|---|---|---|---|
| A value of a known type where generic code asks for a type parameter (breaking) | `Box<T> b = new Box<Int>(...);`, `T one = two;` with a `U two`, `T x = 5;` and the same as an argument, result, field, element or lambda result compiled in many places. The program failed later with a value of the wrong type, or not at all | Compile error at the place, for every spelling of the name: "cannot assign Box<Int> to Box<T> (T is a type parameter of 'wrap' and may be any type)". Use `T`, name the concrete type in the declaration, or cast: `(Box<T>) box` is checked at run time | MYT-752 |
| `T[]` where an `Object[]` is asked for (breaking) | Accepted in generic code, although `Dog[]` for `Object[]` is not | Refused like every other array. Declare the parameter as `<T> f(T[] all)` | MYT-752 |
| Lambdas as arguments in generic code | The lambda for a `Fn<T, T>` had no types: `each(x -> { Int y = x; })` on a `List<T>` compiled, and `isClassOf Fn<Int, Int>` was false for it | Its parameters are `T` and are checked, and it keeps the interface with its type arguments | MYT-752 |
| Array literals of lambdas and of generic objects | `Fn<Int, Int>[] all = [x -> x, x -> x + 1];` and `List<Int>[] all = [names, new ArrayList<Int>()];` were compile errors | Work. A lambda or an object that does not fit is still an error | MYT-752 |
| Type arguments found from an argument of a subtype | `size(new HashMap<String, Int>())` for `<T> size(Map<String, T> map)` needed `size<Int>(...)` | Found: the argument is seen as the `Map` it is | MYT-752 |
| Type arguments found from several arguments | `later(new Dog(), new Cat())` for `<T> later(T a, T b)` was an error, and so was `Animal a = later(new Dog(), new Dog());` | T is the nearest type that all arguments have (`Animal`). `Object` is taken only when the target says it: `Pair<Object> p = pairOf(new Dog(), new Rock());` | MYT-752 |
| Type arguments found from the target | Only in a declaration: `Box<Int> b = empty();` | Also in an assignment to a variable, field or element, in `return`, in the initial value of a field and in arguments of functions, methods and constructors. `T? find()` is found too. Where the arguments say another type, the one of the target is taken if every argument fits it: `Box<Animal> b = boxOf(new Dog());` was an error and makes a `Box<Animal>`, `Box<Animal> b = boxOf(new Rock());` stays one | MYT-752 |
| Generic methods called without type arguments | "Generic method 'map' requires explicit type arguments. Phase 1 does not support type inference for method calls." | Found as for a function, when the method is called on a class. | MYT-752 |
| A generic method called without `this.` in its own class (breaking) | Its type arguments were lost, also written ones: `box<Int>(one)` made a `Box` of an unknown type, and `Box<Int> b = box("text")` compiled | Like `this.box<Int>(one)`: they are bound and checked. An error when nothing says what they are | MYT-752 |
| A generic method that calls itself | `this.deep<T>(item)` in the body of `<T> deep` was "Method 'deep' is not generic but used with type arguments", and a static one called without its class lost its type arguments | Works, with written and with found type arguments | MYT-752 |
| A type parameter with the name of a class | With a `class T` in the program, a cast to `Box<T>` or `T[]` in a method whose `T` was not known compared with that class. `getClass()` on a `new Box<T>(...)` made there threw "Class not found: T" | The two are never mixed up. An unknown type argument is not compared in a cast, is written `*` in messages, and `getClass()` gives `Box` | MYT-752 |
| Libraries | The bounds of a function's type parameters (`<T extends Shape>`) were not in the `.mtcLib` | They are. Bytecode format 23 | MYT-752 |
| Generic methods called on an interface without type arguments (breaking) | The type parameters stayed unknown: `maker.box(new Int(1)) isClassOf Box<Int>` was false, and `Box<Int> b = maker.box(new Dog());` compiled | They are found as for a function or a class, from the arguments and from what the call is used for, and the result is checked. An error when nothing says what they are: "Cannot infer type parameter(s) 'T' for method 'none'". A type parameter that only a lambda could name may still be left out: `stream.map(x -> x * 2)` | MYT-752 |
| `stream.collect(...)` | The type of the result was unknown: a for-each over it was refused, and `List<String> l = ints.collect(Collectors::toList<Int>());` compiled | Known and checked. `List<Int> l = Streams::of(ints).collect(Collectors::toList());` needs no type argument | MYT-752 |
| Generic methods with overloads | A call had to write the type arguments, also with `super.` | The arguments choose the method, then its type arguments are found | MYT-752, MYT-753 |
| A nullable argument for a type parameter (breaking) | A function refused it: `same(found)` with an `Animal? found` was "Cannot pass nullable value to non-nullable parameter 1 of 'same'". A method called through an interface took it, and `Animal a = maker.same(found);` put the null into `a` | T becomes `Animal?`, for functions, static methods and methods alike. The call compiles, and its result is nullable: `Animal? a = same(found);` works, `Animal a = same(found);` is "Cannot assign nullable value to non-nullable type 'Animal'". Where the use of the call says that T is not nullable (`Box<Dog> b = maker.box(found);`) the message says what to do: "'T' is 'Dog' in this call: add a null check, or write 'box<Dog?>(...)' where null is meant" | MYT-752 |
| Generic calls inside a larger expression | A generic call was asked for the type of the whole: `Dog d = new Dog(same(3));`, `dogs[same(1)]` and `(Dog) same(animal)` were "Type parameter 'T' inferred as 'int' from arguments but expected type suggests 'Dog'" | Only the call that gives the value is asked for its type. Arguments, operands, indexes, sizes and the operand of a cast are not | MYT-752 |
| A generic call where an `Object` is wanted | `Object o = same(1);` was "expected type suggests 'Object'", and `return same(1);` in a function that returns `Object` was an error | Works, also as an argument, a field, an element or a branch of a conditional | MYT-752 |
| `x` in `stream.map(x -> ...)` and other lambdas whose result type is open | Had no type: a wrong use was found when the program ran ("Instance method not found: name with 0 arguments in class Int"), `map(x -> x == 4)` gave false for a 4 and `map(x -> -x)` failed | Has the type of the elements. A wrong use is a compile error, `x == 4` compares the number and `-x` works | MYT-752 |
| A value whose type nothing names, where a primitive is needed: `int i = service.convert(one, x -> x)`, `names[...]`, `new int[...]`, `... == 1`, a condition, a switch, `stream.map(x -> x).filter(y -> y == 4)` (breaking) | An `Int` object was taken for the number itself, without an error: `i == 1` was false, `names[i]` used the address of the object, and an `int` could hold a `Dog` or a text. A `Dog` or a number was true as a condition, null was false | The value is checked when the program runs: an `int` stays, an `Int` gives its number, and anything else is a `ClassCastException` ("Cannot cast Dog to int"). The same for `float`, `bool` and `string`, for `&`, `\|`, `^`, `<<`, `>>` and `~`, and for an int beside a float (`service.convert(1, x -> x) * 1.5`) | MYT-752 |
| `stream.map(x -> x + 1).sorted()` | Failed, because the numbers of the lambda were not seen as `Comparable` | Works. A number, text or boolean in a generic place is an object of its class (`Int`, `String`, ...) for `isClassOf` and for casts | MYT-752 |
| A for-each over a generic call | `for (Int x : each(numbers, q -> q + 1))` was "Cannot infer type parameter(s) 'B'", or "Cannot use for-each loop on type 'Object'" for a method of an interface | The type of the loop variable is used | MYT-752 |
| `int` and `float` for the same type parameter | `two(1, 2.5)` for `<T> two(T a, T b)` was "Type parameter 'T' cannot be both 'int' and 'float'" | T is `float` | MYT-752 |
| Bounds of functions and methods (breaking) | Not checked in a call: `max<Pear>(a, b)` for `<T extends Comparable<T>> max(T a, T b)` compiled and failed when `compareTo` was called | Compile error, for written and for found type arguments, also for libraries: "Type argument 'Pear' of function 'max' does not satisfy 'T extends Comparable<T>'" | MYT-43 |
| `max(employee, employee)` where `Employee extends Person` and `Person implements Comparable<Person>` | T was `Employee` | T is `Person`, the class that declares the `Comparable`. `max<Employee>(...)` is an error | MYT-43 |
| Several bounds with a method of the same name | `T extends Reader, T extends Writer`: a call took the first bound that has the method and refused an argument for the other one | The methods of all bounds are the overloads of the call | MYT-750 |
| `this` in a generic class | Had no type arguments: `Box<Node<T>> b = box(this);` was refused in `class Node<T>`, and an overload with a `Node<T>` parameter did not take it | Is a `Node<T>` | MYT-752 |
| Literals as arguments of a generic function | `first([1, 2])` for a `T[]` was refused, and so was `orElse(null, 4)` for a `T?` and a `T` | `first<Int>` and `orElse<Int>` | MYT-752, MYT-755 |
| `new K<>(...)` (breaking) | Did not look at its target, nor at its arguments: `K<Dog> k = new K<>(new Rock());` compiled and put a `Rock` into a `K<Dog>`, and `k.get().bark()` failed when it ran. The object did not know its type arguments: `k isClassOf K<Dog>` was false, also for `K<Dog> k = new K<>(new Dog())` | Finds its type arguments as the call of a generic function does, from the arguments and from the place it is used in (declaration, assignment, field, element, argument, result, lambda, conditional, cast, `await`). The target counts where every argument fits it: `K<Animal> k = new K<>(new Dog());` makes a `K<Animal>`. Only an argument that does not fit is an error: "Type parameter 'T' inferred as 'Rock' from arguments but expected type suggests 'Dog'". Without a target, arguments of different classes make T the nearest type that they share: `new Two<>(new Dog(), new Cat())` is a `Two<Animal>`, and `new Two<>(new K<>(new Dog()), new K<>(null))` a `Two<K<Dog?>>`. Where no type takes them all (`new Two<>(5, "text")`), T stays unknown. The object is the one that `new K<Dog>(...)` makes, for `isClassOf`, `getClass` and casts. Bounds are checked. Where nothing says what `T` is, it stays unknown, as before | MYT-752 |
| `new K<>(...)` as an argument of an overload, and of a class with several constructors | `f(new K<>(dog))` was "no matching overload" for an `f(K<Dog>)` beside another `f`, and `K<Dog> k = new K<>(dog, 2)` was ambiguous between `K(T, int)` and `K(Object, float)` | Both compile, and `f(new K<>(dog))` and `f(boxOf(dog))` also run an `f(K<Animal>)` when no overload takes a `K<Dog>`. Each constructor finds its own type arguments, and the one that `new K<Dog>(dog, 2)` runs is chosen. So `new K<>(dog)` may run `K(T)` where it ran `K(Object)` before | MYT-752, MYT-750 |
| `Box<Int?> b = box(5);` | "Type parameter 'T' inferred as 'int' from arguments but expected type suggests 'Int?'", while `Box<Dog?> b = box(dog);` compiled | Works | MYT-752 |
| `await` of a generic call | `Box<Int> b = await empty();` was "Cannot infer type parameter(s) 'T'" | The type of the variable is used | MYT-752 |
| A row that is a literal | `rows[1] = [1, 2];` was refused for an `Int[][]` | Works, as in a declaration | MYT-749 |
| Conditions in generic code | A value of a `T extends Bool` was no condition | It is, also with `!`, `&&` and `\|\|` | MYT-755 |
| Compile time of nested calls | 48 nested calls of an overloaded method took 4 seconds to compile | Less than half a second | MYT-752 |

What to do when upgrading:

* **Expect new compile errors in generic code** where a value of a fixed type went into a type parameter. The message names the parameter and the function or class it belongs to. In most cases the declaration should say `T`; where the program knows better, cast.
* **A bare call of a generic method of the same class** needs its type arguments written when neither the arguments nor the use give them.
* **New compile errors at calls on interfaces.** Where nothing names the type argument, write it: `maker.none<Int>()`, or give the result a declared type. Where the result does not fit its variable, the program had a value of the wrong type there.
* **New compile errors at calls of functions and methods with bounds.** The type argument does not have the methods that the bound promises. Implement the interface (`implements Comparable<Pear>`), or pass another type.
* **A cast to another type argument.** `(Box<Animal>) maker.box(new Dog())` makes a `Box<Animal>`, but a `Box<Dog>` that was made before is none: `Object o = maker.box(new Dog()); Box<Animal> b = (Box<Animal>) o;` throws a `ClassCastException`. Write `maker.box<Animal>(new Dog())` where it is made.
* **New compile errors at `new K<>(...)`.** An argument does not fit the type arguments of the target, and the written form is an error too: a `Rock` for a `K<Dog>`, null for a constructor `K(T value)` of a `K<Dog>` (declare a `K<Dog?>`), a `Dog[]` variable for the `T[]` of a `Row<Animal>` (arrays and type arguments are invariant: declare the array as `Animal[]`), or a number, text or boolean for an `Object`. A target that is only wider, as in `K<Animal> k = new K<>(new Dog());`, is no error.
* **`isClassOf` and casts of an object made with `new K<>(...)`** see its type arguments now: with `Object o = new K<>(new Dog());`, `(K<Animal>) o` throws a `ClassCastException`, as it does for `new K<Dog>(...)`. Give the variable the type `K<Animal>` where the object is made.
* **A member of the result of a `new K<>(...)`** has its type now: `new K<>(animal).get().bark()` and `new K<>(1).get().foo()` are compile errors, where the missing method was found when the program ran. T may be wider than the argument that is read back: `new Two<>(dog, null).a.name()` needs a null check, because T is `Dog?`, and `new Two<>(dog, rock).a.name()` is an error, because T is `Object`. Keep the argument in a variable, or make two objects.
* **New "nullable" errors at the result of a generic call.** The argument may be null, so the result may be null. Check the argument before the call (`if (found != null) { ... }`) or declare the result as `Dog?`.
* **New compile errors inside lambdas of `map`, `filter` and the like.** The parameter has the type of the elements now, and the message names what does not fit.
* **A new `ClassCastException` ("Cannot cast ... to int")** where the result of a call has a type that nothing names: the value is not what the variable, the comparison or the condition needs, and the program went on with a wrong number before. Text is not converted (`"12"` is no `int`), nor is a `float` to an `int` or an `Int` object to a `float`; write the cast that is meant, `(int) service.convert(...)`. Null compares with `==` and `!=` and matches `case null`; elsewhere it is an error too.
* **Lambdas after such a `map`** are checked against the parameter they are passed to: `stream.map(x -> x).filter(y -> 5)` is "Return type mismatch: expected bool but got int", as it is without the `map`.
* **An unknown element type after `map`:** in `stream.map(x -> x + 1)` the `x` has its type, but the stream it gives is still one of an unknown type. Calls with its elements compile as before; where one of them needs the type, write it: `map<Int>(x -> x + 1)`.

## Unreleased — `void`, names of types, `null` and arrays that may hold it (MYT-748, MYT-749)

| Area | Before | Now | Story |
|---|---|---|---|
| The result of a `void` function, method or lambda used as a value (`int x = log("a");`, `print(log("a"))`) | Compiled in many places; the value was `null` or 0 | A compile error (breaking): a `void` call is a statement and nothing else. A lambda `() -> log("a")` for a `void` method stays valid | MYT-748 |
| Unused variables (warning MT-W2001) | Reported at the top level of a script only | Reported in functions, methods, constructors and lambdas too, once each, also by the language server. A name that starts with `_`, a parameter and a `catch` variable are not reported | MYT-748 |
| A type name that does not exist | `Missing m;` in a field, `List<Missing>` and others compiled, and failed at run time or never | A compile error (breaking): "Undefined type 'Missing'. Did you forget to import it?" (MT-E2007), wherever a type is written | MYT-748 |
| `Missing::count`, a static field of a class that does not exist | An error when the line ran | A compile error | MYT-748 |
| What the compiler knows about `null` after an `if`, a loop, a `switch`, a `match` or a `try` | A check inside one branch could count behind it, so a `null` came through; other checks were forgotten too early, so correct code was refused | Knowledge follows the ways through the code. After `if (k == null) { k = new Node(); }` and after `Node? k = new Node();`, `k` can be used without a check. What only one branch knows is forgotten behind it (breaking where such code relied on it) | MYT-749 |
| `new Box<Apple>(null)` for a parameter of type `T` inside a generic class | A constructor refused what a method takes | `null` goes to an open, unbounded `T` in both | MYT-749 |
| `Apple?[]` | "Expected variable name" | An array whose elements may be `null`: `Apple?[] a = new Apple?[3];`, `Apple?[][]`, `Apple[]?[]`, as a field, parameter, result, type argument and in a cast. Its elements are checked before use as every nullable value. An `Apple[]` can be used as an `Apple?[]`, not the other way round. At run time both are the same type: `isClassOf`, `getClass()` and overloads do not see the `?` | MYT-749 |
| `null` in an `Apple[]` (`a[0] = null`, `Apple[] a = [new Apple(), null]`) | Accepted | A compile error (breaking): declare the array as `Apple?[]`. `T[]` inside a generic class still takes `null` | MYT-749 |
| An element of a `new Apple[3]` that was never set | Read as `null` into a variable without `?`; the program failed later, or not at all | **Behaviour change**: a `NullPointerException` where it is read: "Element 0 of the 'Apple[]' was never set. Set it before it is read, or declare the array as 'Apple?[]'". `a[0] == null`, `a[0]?.x`, a variable or parameter declared with `?`, `print` and joining it to text still get the `null` | MYT-749 |
| An array that may be `null` (`int[]? row`): `row[0]`, `row[0] = 1`, `row[0]++`, `row.length` and `for (int x : row)`, also a collection as the source of a for-each | Compiled, and failed at run time | A compile error, as for every other use of such a value (breaking): check it first, or write `row?.length` | MYT-749 |
| `return null;` in a function declared to return `int[]?` | "Return type mismatch: expected int[] but got object" | Compiles | MYT-749 |
| `Method.invoke`, `Constructor.newInstance` and `InvocationHandler.invoke` | Declared `Object[] args` | Declared `Object?[] args`, as an argument may be `null`. An `Object[]` can still be passed, and a handler that declares `Object[] args` still works | MYT-749 |
| Two overloads that differ only in the `?` of a type argument, `f(Box<A> x)` and `f(Box<A?> x)`, in a program run from its `.mtc` | The first one ran for both calls | Each call runs its own method, as when the source is run | MYT-749 |
| `Field.getType()`, `Method.getReturnType()`, `getParameterTypes()` and `Parameter.getType()` for a type like `Box<A?>` | A class `Box<A?>` of its own when the source was run, `Box<A>` from the `.mtc` | `Box<A>`, the class every `new Box<A?>()` has. `getTypeName()` and the other names keep the declared `?` | MYT-749 |
| `null` and the order in which the parts of an expression run: arguments, receiver, elements of a literal, the index of a store, the branches of `?:` | All arguments were checked, and the overload was chosen, with what was known before the call: `f(k = null, k)` passed a `null` for a `Node`, and `f(k = new Node(), k)` was refused | Every part is checked with what is known when it runs, from left to right (breaking where such code let a `null` through) | MYT-749 |
| What counts as a value that is not `null` in an assignment | `await f()`, the result of an interface method, of a generic call `id(apple)` and `(a = b)` did not | They count: after `a = await load();` with a `Promise<Apple>`, `a` can be used without a check | MYT-749 |
| `<T> first(T[] a): T` called with an `Int?[]`, or `open(Box<T> b): T` with a `Box<Int?>` | The result was an `Int`: `Int z = first(a);` compiled and could hold `null` | The result is an `Int?` (breaking where it was used as an `Int`) | MYT-749 |
| Static fields and `null` | `if (inst != null) { S::inst = null; return inst.v; }` compiled, and `S::inst.v` needed no check of a `static Node? inst` | `inst`, `S::inst` and `Sub::inst` are one field for the checks, and a field that may be `null` needs one like every other (breaking) | MYT-749 |
| A static field named through a subclass (`Sub::count`, declared in the parent) | Had no type for the compiler: `string s = Sub::count;` compiled for an `int` | Has the type of its declaration (breaking where another one was used) | MYT-749 |
| `for (Node? n = head; ; n = n.next) { if (n == null) { break; } ... }` | "Cannot access field 'next' on nullable receiver" | Compiles: the update knows what the guards of the body made sure of | MYT-749 |
| `new Int[]?[2]` | A parse error, though the message for a row that was never set tells to declare such an array | An array of two rows that may be `null` | MYT-749 |
| Reading or storing a field of an element that was never set (`points[1].x`) | "Cannot access field 'x' on null object" | "Element 1 of the 'Point[]' was never set. ...", as for a call on it | MYT-749 |
| `Bool && null`, `Bool \|\| null`, `if (null)`, `!null`, `null ? 1 : 2` | Compiled; a `bool` could hold `null` | A compile error (breaking) | MYT-755 |
| `function f(void x)`, `public void x;`, `void[]` | Compiled | "A parameter cannot be void: only a function returns void" (breaking) | MYT-748 |

What to do when upgrading:

* "Undefined type": import the type, or correct its name.
* An array that takes `null`, or whose elements are set later and read before: declare it as `Apple?[]`, and check an element before you use it.
* "may be null" behind a branch or a loop: check the variable there, or copy a field to a local variable first.
* The warning MT-W2001 for a variable that is meant to be unused: start its name with `_`.

## Unreleased — run-time errors that a script can catch (MYT-748)

| Area | Before | Now | Story |
|---|---|---|---|
| `o[0]`, `o[0] = x` and `o.length` where an `Object` or a `T` holds no array | Ended the program with "ARRAY_GET: Invalid array type"; `catch` and `finally` did not run | **Behaviour change**: a `ClassCastException`, "Cannot access an element of Int: it is not an array" | MYT-748 |
| An object with other type arguments than the elements of its array (`Box<String>` into a `Box<Int>[]` seen as `Object`), a negative array size, and `grid[i] = row` on an array created with all its sizes | Ended the program | **Behaviour change**: a `ClassCastException`, an `IllegalArgumentException` and an `UnsupportedOperationException` | MYT-748 |
| For-each over an element of an `Object[]` or a `T[]`, or over a `toArray()` that returns `Object` | Ended the program with "Instance method not found: iterator ..." or "GET_ITERATOR requires an object instance" when it was no `Iterable`; an `int[3][2]` was refused too | A `ClassCastException`, "Cannot iterate over Int: it is neither an array nor an Iterable". Every kind of array is iterated, when the program has `lib/iterators/ArrayIteratorHelper.mt`. **Behaviour change**: a class with an `iterator()` that does not say `implements Iterable` is refused there, as it is for a typed source | MYT-748 |
| An `iterator()` that returns `null` | A `NullPointerException` in the interpreter; in compiled code, and for a variable that is not nullable, an error that ended the program | A `NullPointerException`, "Cannot iterate: iterator() returned null", in both | MYT-748 |
| `throw` of a `null` that the compiler could not know (a field that nobody assigned; a literal `null` or a value that may be null is a compile error, MYT-754) | Ended the program with "Only classes that inherit from Exception can be thrown" | **Behaviour change**: a `NullPointerException`, "Cannot throw null" | MYT-748 |
| `substring` with a start outside the text or a negative length, `Random.nextInt` and `nextFloat` without a range | Ended the program | **Behaviour change**: an `IndexOutOfBoundsException` or an `IllegalArgumentException` | MYT-748 |
| Plugins: `raiseError`, `__plugin_load` and `__plugin_unload` | Ended the program, though the documents promised an exception | An exception: of the class the plugin names, if the program has that exception class, else a `RuntimeException` with "type: message" | MYT-748 |
| A call into a plugin or library that is unloaded, or of a function the host did not register | Ended the program with "Function not found: ..." | An `IllegalStateException` with the same text | MYT-748 |
| `new int[n][n]` with more elements than an array can have, in compiled code | The process died without a message | The error of the interpreter, "Array exceeds maximum element count" | MYT-748 |

What to do when upgrading: look at each `catch (Exception e)` and `catch (RuntimeException e)` around such code; it takes these errors now, and `finally` blocks run. A program that catches nothing still ends at the same place, with a new text for some of the errors. The exception classes must be part of the program, as for a `NullPointerException`. The page "Exceptions" of the standard library lists which errors are exceptions, and which still end the program: a division by zero, a shift outside 0 to 63, a stack overflow, an array too large for the memory, and an `await` that would never end.

## Unreleased — what operators take (MYT-755)

| Area | Before | Now | Story |
|---|---|---|---|
| Counting with an `Object`, a `T` or an interface that `Int` implements (`Comparable<Int>`) (breaking) | `o + 1`, `o - 1`, `o + o`, `a + b` of type `T` and `o < o` compiled. They worked when the value was a number of the right kind and failed at run time otherwise | Compile error. Cast first: `(Int) o + 1`. In generic code give the type parameter a bound (`<T extends Int>`). `"" + o`, `o + "a"` and `point + o` still join texts | MYT-755 |
| `-`, `*`, `/`, `%` and `<`, `<=`, `>`, `>=` with something that is no number (breaking) | `true < false`, `"a" < "b"`, `point - 1`, `point < point`, `row < row`, `~5.5` and `-null` compiled and failed whenever they ran | Compile error at the operator, with the types of both operands | MYT-755 |
| A `Bool` object and a number (breaking) | `new Bool(true) + 1` was the text `true1`, while `true + 1` was an error | Compile error for both | MYT-755 |
| `==` and `!=` between boxes of different kinds (breaking) | `new Int(1) == new String("1")` compiled and was always `false` | Compile error, as for `1 == "1"`. An `Int` and a `Float` may still be compared. Two such objects are never equal: compare their values | MYT-755 |
| `&`, `\|`, `^`, `<<`, `>>` with `Int` objects | Compile error, although `+` and `~` took them | They work, the result is an `int` | MYT-755 |
| `%` with floating-point numbers | Compiled and failed at run time | The remainder with the sign of the left operand: `7.5 % 2` is `1.5`, `-5.5 % 2.0` is `-1.5`. `% 0.0` throws "Modulo by zero". `Float` has a method `modulo` | MYT-755 |
| `+x` | "Unsupported unary operator", without a place | Gives the number | MYT-755 |
| `5 / 0`, `5 % 0` and `5.5 / 0.0` written with literals | Gave `0` | Fail with "Division by zero" or "Modulo by zero", as with variables. **Behaviour change** | MYT-755 |
| Error texts of operators | "cannot apply '<' to object and int" | They name the types as written: "to Point and int" | MYT-755 |
| Operands and `case` labels in the editor | Errors showed up only when the program was compiled | The language server reports operands that an operator does not take, and labels that can never match, while you type and with the compiler's text. It leaves out operands whose type it does not know for certain | MYT-756 |

What to do when upgrading: compile your programs once. Where an `Object` or a `T` is counted with or compared by size, add a cast such as `(Int) o`, or a bound such as `<T extends Int>`. To join a `Bool` and a number as texts, write `"" + flag + 1`. To order texts, use `compareTo` of `String`. If you keep a copy of the standard library, update it: old copies of `String.mt` order two texts with `<` in `compareTo`, which failed when it ran and is a compile error now, and `Float.mt` has the new method `modulo`.

## Unreleased — value objects, constructors and small gaps of the syntax (MYT-747, MYT-751, MYT-753)

| Area | Before | Now | Story |
|---|---|---|---|
| A method call on a value object whose arguments change that object, such as `p.add(p.y = 5)` or `c.add(c.next())` | The method ran on the value from before the arguments, and storing the result dropped what they had changed | The arguments run first, then the object is read, as for `p.x = (p.y = 5)`. This holds for a variable, a field, an array element, a static field and a field of a field. **Behaviour change**: an argument that sets a value field to `null` makes the call fail | MYT-747 |
| `super.v.x = 3`, `super.v.x++` and `super.v.bump()` with a value object `v` of the parent | Compile error "Cannot modify a field of a value-class temporary", and the change of a method was dropped | They change the field of the parent | MYT-747 |
| `pairs[i].a.x = 5` with value objects in an array | Compile error: copy the element first | Works | MYT-747 |
| `this(...)` that is not the first statement of a constructor (breaking) | Accepted after other statements, in a branch and in a lambda. The parent's constructor and the initial values of the fields ran twice | Compile error, in the editor too. In a method the error says what `this(...)` is for | MYT-751 |
| Constructors that call each other in a circle with `this(...)` (breaking) | "Stack overflow" when the program ran | Compile error at the `this(...)` | MYT-751 |
| A parent class with private constructors (breaking) | A subclass could call them without a word, by `: super()` or by leaving it out | Compile error, in the editor too: a class whose constructors are all private cannot be extended, and a private constructor without parameters is not called for you. `Method`, `Field`, `Class` and `Constructor` of the reflection library are such classes | MYT-751 |
| `super.id<Int>(x)` | Syntax error, so a generic method of the parent could not be called with its type arguments | Works. `super.id(x)` without them was accepted, and the method failed when it used its type parameter ("Type parameter 'R' is not bound"). They are found now from the arguments and from what the call is used for, as for `this.id(x)`, also when the parent has several methods of the name; an error when nothing says what they are (breaking) | MYT-753, MYT-752 |
| Type patterns of `match` | Only a class or interface without type arguments | Every type that `isClassOf` takes: `case Box<Int> b`, `case int[] r`, `case T[] a`. `case Int? n` and a type without a name after it have an error of their own | MYT-753 |
| A cast in front of a lambda | `(Num) n -> n + 1` and `(Num) async (n -> n)` were syntax errors | Both work. `async` in front of something that is no lambda was ignored and is an error now (breaking) | MYT-753 |
| `async function f()` | "Unexpected token in primary expression" | The error says where `async` goes: `function async f()` | MYT-753 |
| An unknown type in `isClassOf` or in a type pattern (breaking) | Never matched, without an error | Compile error "Undefined type 'Missing'. Did you forget to import it?", in the editor too | MYT-748 |
| Indexing something that is no array, such as `list[0]` or `text[0]` (breaking) | "ARRAY_GET: Invalid array type" when the program ran | Compile error: "Cannot index a value of type 'List<Int>': only arrays have elements. Use get(...) and set(...)". An `Object` or a type parameter may hold an array, so it is still checked at run time | MYT-748 |

What to do when upgrading:

* Move `this(...)` to the start of the constructor, and compute its arguments in the call or in a static method.
* Make a constructor `protected` or `public` if other classes extend the class.
* Write the type arguments in `super.method<Type>(...)` where the compiler cannot find them.
* An "Undefined type" at an `isClassOf` or a `case` means a missing import. The test never matched before.

## Unreleased — exceptions, lambdas and arguments in compiled code, code that never runs (MYT-754)

| Area | Before | Now | Story |
|---|---|---|---|
| A for-each over an iterator that an exception leaves | `close()` ran after the last element, a `break` and a `return`, but not when the body, `hasNext()` or `next()` threw: a file or a stream behind the loop stayed open | `close()` runs, once, before a `catch` or `finally` around the loop, and the exception goes on. With nested loops the inner iterator closes first. When `close()` throws too, the first exception goes on and the one of `close()` is dropped. **Behaviour change** | MYT-754 |
| Functions and loops with `try`, `catch` or `finally` | Always ran in the interpreter, and so did a loop with a `try` in it | Compiled by the JIT, the handlers too. A loop with `try`, `catch` and `finally` takes less than half the time (benchmark `try_catch_finally_hot`: 510 ms before, 219 ms now), one that throws in every round 16 % less | MYT-754 |
| Functions that create a lambda | Always ran in the interpreter, and so did every loop of a function while a lambda held its variables | Compiled when the lambda only reads the variables of the function, as in `list.stream().filter(x -> x > limit)`. The stream benchmarks take 23 to 35 % less time. A function whose lambda assigns one of its variables stays in the interpreter; `--jit-stats` calls it `LAMBDA_ASSIGNS_VARIABLE` | MYT-754 |
| An exception of a constructor, or of a function that calls itself, in compiled code | The code after the call ran on until the next call or the end of the function: a counter could count an object that was never made, and a function that calls itself could go on without an end | The function stops at the call, as in the interpreter | MYT-754 |
| Objects in many nested blocks across calls | With more than eight blocks open over a function and the functions it calls, compiled code could give an object back while it was still used, and crash | The blocks are counted over calls | MYT-754 |
| Calls with more than 16 arguments in hot code | The function or loop around the call was never compiled and ran in the interpreter. The receiver of a method counted as an argument | Compiled like any other call: functions, methods, static methods, constructors and value objects, with any number of arguments | MYT-754 |
| `new T[a][b]...` with more than 16 dimensions in a hot loop | The program ended without an error message (access violation) | Works | MYT-754 |
| An object that a function replaces in its own parameter (`node = node.next;`) | Kept alive by compiled code until the call returned, so walking a long list needed memory for all of it | Free as soon as nothing uses it, as with `--no-jit` | MYT-754 |
| Calls from compiled code | Every call cleared and filled an area for 17 values and copied the arguments up to three times | The called function takes the arguments from where they are. Measured against the version before: a reflection handle in a loop takes 20 % less time, calls through an interface 10 %; other calls did not change measurably | MYT-754 |
| Functions and loops that call a function of the host program or of a plugin (`__native__...`), or a global function of a linked `.mtcLib` | Never compiled, however often they ran | Compiled like any other | MYT-754 |
| Calling a function of a plugin after `__plugin_unload`, in a script that was run directly | The program ended without an error message (access violation) when the same call had run before | `Function not found: __native__...`, as the first call after the unload gave before | MYT-754 |
| A `.mtc` that a host program compiled, run where one of its functions is not registered | The call ran the script again from its start and ended in "Stack overflow" or "ran past the end of program" | `Function not found: __native__...` | MYT-754 |
| Functions of only `int`, `float` and `bool` that call one whose result is an object or a string | Never compiled | Compiled | MYT-754 |
| Literals in a text, such as `"a" + "b" + 1 + x` | Joined at compile time only in simple declarations. In `switch`, `match`, conditions, constructors, lambdas and arguments they were joined at every run | Joined at compile time everywhere. The text is the same. Numbers in front of a text (`1 + 2 + "x"`) are still added as numbers first | MYT-754 |
| Statements behind a `return`, `throw`, `break` or `continue` | Left out of the compiled program before anything was checked, in functions, lambdas, loops and `case` blocks: `return k; int x = "a";` compiled | **(breaking)** Checked like all other code, in every body, and then left out of the compiled program. An error in them is a compile error; delete or repair the statement | MYT-754 |
| Functions and classes declared behind a `throw` or `return` at the top level of a file | `Function 'g' not found`, although `g` is declared | Known in the whole file, as everywhere | MYT-754 |
| The branch or loop that a literal `true` or `false` rules out (`if (false)`, `while (false)`) | Checked, and part of the compiled program | Checked, and left out of it | MYT-754 |
| `break` or `continue` outside a loop, in a function or lambda that has no other end | The error was about a missing `return`, or there was none | `Break outside of loop or switch`, at the `break` | MYT-754 |
| The error of a for-each over something that is not iterable | Named its place twice: `Error at a.mt:2:8: Type error: Cannot use for-each loop on type 'A' - it does not implement Iterable<T> interface` | `Cannot use for-each loop on type 'A': it does not implement Iterable<T>` | MYT-754 |
| `public async function f()` in a class or an interface | `Expected type`, or `Only function signatures allowed in interfaces` | `'async' of a function comes after 'function': 'function async f()'`, as outside a class | MYT-753 |
| `throw` of something that is no exception | `throw "text"`, `throw 42`, `throw new Shape()` compiled. When the statement ran it was an error that no `catch` takes, and the JIT never compiled the function | **(breaking)** A compile error at the value. Also for `null`, a branch of a conditional that is `null`, a value whose type is nullable, and a type parameter without the bound `extends Exception` | MYT-754 |
| Loops of a long script | The time to compile them grew with the square of the script's size: 7.7 s for 800 loops and 800 variables | 0.7 s. A loop loads and stores only the variables it names | MYT-754 |
| `--profile` | Calls from interpreted code to compiled functions were not counted | Counted. Calls that compiled code inlines, or that a compiled function makes to itself, still are not | MYT-754 |
| String literals as arguments | A literal that only the call referred to was pooled again in every round of a loop | The program holds its literals: overload_dispatch_hot takes half the time, with and without the JIT | MYT-754 |
| Calls with explicit type arguments | Every call such as `c.isA<Dog>(a)` allocated a list, which was slow in some programs | No allocation for it: generic_instance_dispatch_hot takes 0.28 s instead of 0.35 s | MYT-630 |

What to do when upgrading:

* **An iterator's `close()` is called in more cases.** Look at iterators of your own: `close()` may now run after `hasNext()` or `next()` has thrown, so it must not depend on the element that failed. It still runs at most once for a loop.
* Code that called `close()` itself in a `catch` around a for-each can leave that out; if it stays, `close()` runs twice.
* Replace `throw "text"` by `throw new Exception("text")`.
* Delete or repair statements behind a `return`, `throw`, `break` or `continue` that have an error.

## Unreleased — libraries at run time, project files, the debugger, `mtpm` (MYT-757)

| Area | Before | Now | Story |
|---|---|---|---|
| A script of a project with compiled packages (`.mtcLib`), run directly | The packages were not there: "Undefined function", "Class not found". Only `--build --exe` worked | Runs with the packages of the `.mtproj` above it, also with `--compile`, `--debug`, `--profile` and `--benchmark=<script>`. When a package is missing, one warning on stderr names it and the script runs with the others; `import lib` of the missing one gives the reason. A build needs all of them | MYT-757 |
| A `.mtc` of such a project | Failed at the first call into a package | The file lists the libraries it was compiled with (name, version, build), and a run loads them from `libs` beside the `.mtc`, the `libs` and search paths of the project above it, `~/.mtype/libs`, `MTCPATH` and `~/.mtype/registry`. A missing one is an error that lists these places. Another build of the same version is used, with a warning | MYT-757 |
| `import lib "Name";` (breaking) | Any name was accepted and had no effect | A compile error when the project has no `<Package>` of that name. The editor reports it too | MYT-757 |
| `<Package Version="2.0.0">` and a library file of version 1.0.0 (breaking) | Linked without a word | An error that names the file and both versions | MYT-757 |
| Library compiled with an older build of its own package | Not noticed | Warning `MT-W2004` of a build and of a direct run, and a line on stderr for `Library::load`: build that library again | MYT-757 |
| `libs` beside an executable | Held only the packages the project names, and in some cases another version than the pinned one; a scoped package could not be copied. The executable loaded every library in it, and looked into the `libs` of the current folder first | Holds the very files the program was compiled with, and those they need. The executable loads the libraries it was compiled with, from its own `libs` first and never from the current folder. **Behaviour change**: a library that you drop into `libs` no longer loads by itself; load it with `Library::load` | MYT-757 |
| `Library::load("dir/Cells.mtcLib")` | Looked for a library that Cells needs in the `libs` of the current folder, not beside Cells | Looks in the registry, beside Cells, and where the libraries of the program are. **Behaviour change**: not in the `libs` of the current folder | MYT-757 |
| Using a `Class`, `Field`, `Method` or `Constructor` kept from an unloaded library | Ended the program: "Stale reflection handle" was no exception that a script can catch | Throws an `IllegalStateException` with that message | MYT-757 |
| Names of projects and packages (breaking) | Any text. `a:b` wrote `a:b.exe` into a hidden stream of a file `a` on Windows, and `../up` wrote outside the output folder | An error at the place in the project file when a name or a version cannot be a file name on every system: `/ \ : * ? " < > \|`, a dot or space at the end, `CON`, `NUL`, ... `@scope/name` stays allowed. `--init` and `--init-workspace` refuse such a name too | MYT-757 |
| `<Package>` without a name or version (breaking) | Skipped | An error at the element | MYT-757 |
| `mType --build` | Wrote a `.mtc` for every source file, each with all it imports: 26 files and 12.6 MB for a game of 1.6 MB | Compiles every file, but writes a `.mtc` only for those a run can start with. A file that another one imports and that only declares classes, interfaces, functions or annotations gets none, and an old one is deleted. **Behaviour change** for scripts that run such a file: use `mType --compile <file>`. A new line says how many were written | MYT-757 |
| `mType --clean` | Deleted the folder in `<Output Directory>`, wherever it was, such as `../shared` | Refuses a folder that is not below the project folder, also behind a link, and one that has `.mt` or project files. Building into such a folder still works. **Behaviour change** | MYT-757 |
| `--debug` and `--profile` after a call from native code (`print` of an object with `toString`, `Method.invoke`, the static initializers of a library) | The debugger lost the script's own frame, one for each such call; the profiler printed "mismatched function exit" for them and for each super constructor and `super.method()`, and did not count them | The stack is right, and the profiler counts them | MYT-757 |
| A host that loads another program into the same `ScriptInterpreter` | Did not load libraries at all | The libraries of the first stay loaded. When the second was compiled with another version of one, loading it is an error; with another build of that version, a warning on stderr | MYT-757 |
| `mtpm` with a project file it cannot read | Printed a warning, did nothing and reported success | An error with the place in the file; the exit code is 1. `mtpm add` refuses a name or version that no project file may have, before it writes it | MYT-757 |
| Call stack of the debugger after an exception | Showed the functions the exception had left, one more for each exception; a step over or out stopped in the wrong place | The calls that are running, each with the line it is at (it used to be the line it was called from, and always line 1 for `<main>`) | MYT-757 |
| Stop at an exception (`all`, `uncaught`) | Came after the search for the handler: the finally blocks had run, and the calls and variables were those of the catching function, or none | Stops at the throw, before any finally block, with its calls and variables; once for each exception, also when it leaves a native call or is awaited | MYT-757 |
| A breakpoint in a loop, or in a function that is called again | Was hit once, unless the script stopped somewhere else in between | Is hit at every visit of its line. A condition and a log point are evaluated once per visit, not once per instruction | MYT-757 |
| Breakpoints and exceptions in the `toString()` of a text concatenation and in an async method started by native code | Never stopped | Stop | MYT-757 |
| `STACKTRACE` of the debug protocol (behaviour change for own clients) | `frame0` was the script | `frame0` is the innermost call, as the clients read it | MYT-757 |
| `mType --debug` | Went on after `TERMINATED` until the client closed its input or ended it; after an uncaught exception without `TERMINATED`; the exit code was always 0 | Ends when the script ends. An uncaught error is reported as without `--debug`, `TERMINATED` follows, and the exit code is 1. When the client goes away, the script runs on instead of waiting for ever | MYT-757 |
| `mtpm remove` | Left the package in `mt_modules` and in `mtproj.lock` when there was a lock file, and said "Removed" for a name that was not there | Removes the package and what only it needed, keeps the versions of the others, and says when another package still needs it. An undeclared name is an error with exit code 1 | MYT-757 |
| `mtpm add`, a changed version range, `mtpm remove` | `add` looked up every package again, so others got new versions as well; a changed range had no effect on a package in the lock file | A locked version stays while it is in every range that asks for the package. Only a conflict moves it, with the packages that lead to the conflict. The package that `add` names gets the highest version of its range; `--force-resolve` looks all of them up again | MYT-757 |
| Garbage collector: a large live structure, such as a list of 30,000 objects linked to each other | A collection gave up below a depth of 10,000 or after 10,000 objects, and could clear objects still in use: their fields were null afterwards | Follows every object. When the time of a collection is over, it finishes with the suspects it has marked and keeps the others for the next one | MYT-757 |
| Forced collection (at the end of a program, in tests of a host) | Stopped after 50 ms by the clock, without a word | Has no time limit; `GC::forceCollect()` returns false when another collection is running. `--gc-stats` shows "Unfinished Collections" instead of "Aborted Collections" | MYT-757 |
| `Version` of a `<Package>` | `mType` and `mtpm` read it with different code; `=1.2.0`, `1.2`, `1.x`, `^1`, `>=1.0.0, <2.0.0`, `^0.9.0 \|\| ^1.0.0` and `latest` fitted no library, without a word about the form | One parser for both reads all of these ([the forms](website/docs/cli/projects.md#versions)). Both also take a version with a suffix such as `1.0.0-beta`, by exactly its text, and an empty version is an error. A text with a sign of a range that has none of the forms is an error at its place in the project file, and the error lists the accepted forms | MYT-757 |
| A range and the libraries on disk | Took the highest version of the registry, which was then refused, without a look at `libs`; `libs/Cells-1.0.0.mtcLib` was not found for `^1.0.0` | Takes the highest version that is in the range; a place without one is passed over. `<name>-<version>.mtcLib` is found for a range too | MYT-757 |
| `getSourceFile()` of an interface | Empty when the program came from a `.mtc` or from a project with packages | The file that declares it. Stored in the `.mtc` (format 23, not released before) | MYT-757 |
| `--find-script-classes`, `--test-script-objects` | Did not read the project of the script: `import lib` was an error | Have the packages and search paths of the project, as a run has | MYT-757 |
| `mType --clean` | An output folder that is a file ended in a raw error; `<Output Directory="libs" />` deleted the compiled packages of the project | Refuses both and says why | MYT-757 |
| `mtpm add` of a package that the project lists | Added a second entry, also when the installation then failed | Changes the entry; it keeps its place, and its source unless `--source` names another. The `.mtproj` is written only when the packages are installed; the rest of the file, its line ends too, stays as it is | MYT-757 |
| Version conflict in `mtpm` | Was reported although another version fitted all ranges, depending on the order of the packages; the error named one of the ranges | Is an error only when the ranges have no version in common that can be found; the error lists who asks for which range | MYT-757 |
| Static fields without a value in a class of a `.mtcLib` | Were null: `n++` failed in the program that links the library | 0, 0.0, false or the empty text, as in one file | MYT-757 |
| Constant expressions as annotation arguments in `--compile` and `--build` (behaviour change) | Were refused, or lost: the annotation had its default value, as in the methods of an interface | Are the same as in a direct run. One that a run refuses is an error in a build too | MYT-757 |
| Output of `mType --build` | "Successfully compiled to .../Lib.mtc" for every file, also when no such `.mtc` is there afterwards | "Written: <file> (n instructions, m classes)", or "No .mtc for <source>: the files that import it have it". `--compile` prints what it did | MYT-757 |
| `mtpm install --force-resolve` | Kept the installed files of a package whose version stayed the same, also when the registry had other content for it | Copies every package again | MYT-757 |
| A host that runs a script without a project after one with a project | Gave it the packages and search paths of the first | Starts without them | MYT-757 |

What to do when upgrading:

* Put the version you really use into `<Package Version="...">`. A project whose library never matched does not build any more.
* Correct the `import lib` lines that name no package.
* Rename a project whose name cannot be a file name.
* If an executable relies on libraries that you add to its `libs` folder, load them with `Library::load`.
* If a script runs single files of `--build`, check that they are still written.

For hosts that embed the debugger: `DebugHookHelper::shouldPause` and `handleException` take the calls of the VM (`debugger::IScriptCalls`), `DebugServer::run()` without a line reader and `DebugHookHelper::notifyException` are gone, and `enterFunctionHook`/`exitFunctionHook` are only for frames of the host itself, such as `<main>`.

For hosts: when the libraries of a `.mtc` cannot be loaded, the VM keeps pointing to the program, which now stays alive until the next one. `MtcPathResolver::resolve` takes a version text as its second argument (it may be empty), `getSearchPaths` and `getRegistryRoots` are gone (`describePlaces`), and `packagemanager::SemVerRange` has its own header.

## Unreleased — the language server (MYT-756)

| Area | Before | Now | Story |
|---|---|---|---|
| Rename of a name that closed files use | Only the files that were loaded were changed, without a word. What was loaded depended on earlier requests: the same rename could change one file, or be refused after a Find References | Changes every `.mt` file of the workspace that uses the name, open or not. Where the server cannot tell two things with one name apart it refuses and says why. **Behaviour change** | MYT-756 |
| Find references | Parsed every file of the workspace and kept them in memory. With 5100 files the first request took 136 s and each later one about as long. Calls on a receiver of an inherited or an interface type, and calls in files that declare nothing, were missing | Parses only the files that have the name in their text: 3 to 5 s, and 1 s for a less frequent name. `ArrayList.add` has 707 instead of 594 results, `Iterator.hasNext` 176 instead of 3. The answer is complete while the workspace is still being indexed after the start | MYT-756 |
| Find references on a class or an interface | Also listed the name in comments, texts and import paths | Lists only uses in code | MYT-756 |
| Callers in the call hierarchy | Only those in loaded files, matched by the method's name | Those in the whole workspace, by the type of the receiver, as in Find References | MYT-756 |
| A request that takes long | Every later request waited for it, and `$/cancelRequest` was ignored: a hover after Find References took 139 s | The server reads its input while it works. A cancelled request ends at the next file with the error `-32800`, one that still waits is not run any more | MYT-756 |
| Several `.mtproj` in the opened folder | One of them, that with the shortest path, counted for all files. The others showed "cannot find module" | Each file has the nearest `.mtproj` above it, as for the compiler, also one above the opened folder. A `.mtproj` that cannot be read affects only its own files. The VS Code extension reports a changed `.mtproj`, and the server reads it again at once | MYT-756 |
| Quick fix "Implement interface methods" | Left out the type parameters of a generic method and `async`, so its result did not compile | Writes both, the type parameters with their bounds | MYT-756 |
| Inlay hints and rename in long files | The time grew with the square of the length: 0.8 s and 2.6 s for 8000 lines | Grows with the length: less than 0.1 s for the hints, about 0.2 s for a rename | MYT-756 |
| Entries of a `.mtproj` in the editor | Read with regular expressions: `<Alias Path='libs' Name='@l' />` was not found, so its imports showed MT-E6002 although the program ran. A `<SearchPath>` in a comment, or outside of `<Imports>`, counted | Read by the parser of the compiler, with the same result: search paths, aliases and the packages for `import lib` | MYT-756 |
| Find references on a variable | Every place in the file with the same text, also variables of other functions, comments and texts. Without the declaration a `return x;` was left out | The uses of this variable, by its scope. A variable of the top-level code is also found in the other files of its programs | MYT-756 |
| Find references on a field | The same search by text in one file | The uses in every file, by the type of the receiver | MYT-756 |
| Rename of a variable | Refused when the file has another variable, member or function of that name | Renames the one at the cursor. A rename of a field, function or type leaves variables of its name alone | MYT-756 |
| Rename and references with two programs in one folder | Classes, functions and variables were told apart by their names only: a rename of `Person.setName` also changed a class `Person` of another program, or was refused | A name means the one of its own program: the one that the file declares or imports, or that the imports of a program bring together with it | MYT-756 |
| Rename of a name that also means something else | Also changed the `length` of an array or a text and the value of an annotation (`@Info(min = 3)`) | Each place is decided by what it means there | MYT-756 |
| Rename where a place can't be decided | Missed a use in a file that neither imports nor names the class, or refused because the name occurs twice | Finds such uses. Where the type of the object is not known and several classes have the member, or the file has a syntax error, it refuses and names the file and the line | MYT-756 |
| Rename of a `@Getter` or `@Setter` field | Left the calls of `getX` and `setX`, and the program no longer compiled | Renames them too | MYT-756 |
| Rename of a method that others call by its name | `toString`, `equals`, `hashCode` and the life cycle methods of a `@Script` class were renamed, and no longer called | Refused with the reason, as are the names of annotations and what `@Builder` generates | MYT-756 |
| Rename to a name that is taken | Edited anyway: the program declared a name twice, or a use meant something else from then on | Refused with the name and its place: where one of the two would hide the other, for a member of a parent class or a subclass, a function, class or import alias of the same program, names of the language, and a first letter that the compiler does not accept. A method or function may still become an overload with another number of parameters | MYT-756 |
| Rename of a function or method with the name of a variable in scope | `int size = size();`: the call counted as a use of the variable, for rename and references, so it was missed or changed with the variable | A call means the function or method, as for the compiler | MYT-756 |
| Rename in the standard library | Refused below a folder `lib` only: `Exception` of the installed package mTypeLib could be renamed, and could no longer be caught | Refused in the package too | MYT-756 |
| References through an import alias | `new Bar()` was no use of `Foo`, and a member called on a `Bar` was missing | Found; the names in an import list count for functions too | MYT-756 |
| Positions behind non-ASCII text | Counted in bytes: behind `"ééé"` every result was 3 columns too far to the right, and a click was read at the wrong place. Rename refused such a line | Counted in UTF-16 units, as editors do, in every request and answer | MYT-756 |
| Files that start with a byte order mark | Were not found by references, workspace symbols and rename as long as they were closed | Are read as the compiler reads them | MYT-756 |
| References of a type parameter | `T` listed the `T` of every other declaration in the file | The uses of this `T` only | MYT-756 |
| Colours and code lenses of a file with many classes | Grew with classes times lines: 103 s and 32 s at 28,000 lines | 0.3 s and 0.1 s | MYT-756 |
| Code actions, hover, incoming calls and inlay hints of a long file | Read the file again for each class, call or line | Read it once | MYT-756 |
| A file whose interfaces share their parents in many ways | An ancestor was visited once for each way up: `deepAndWideInterfaces.mt` took 3 s to open | Visited once, 0.04 s | MYT-756 |
| Conditions of `if`, `while`, `do`, `for` and `?:` in the editor | `if (door)`, `while ("a")` and `n ? 1 : 2` were errors only when the program was compiled | The language server reports a condition that is no bool while you type, with the compiler's text, and a `Bool?` that nothing in the function may have checked | MYT-756 |
| `a[i]` of something that is no array in the editor | `text[0]` and `list[0] = x` were errors only when the program was compiled | The language server reports them, with "Use get(...) and set(...)" for a class that has these methods | MYT-748 |
| Constructors in the editor | `new` or `super(...)` of a private or protected constructor from outside, and `this(...)` that comes back to where it started, were errors only when the program was compiled | The language server reports them when it is certain which constructor the call runs. An error in the builder that `@Builder` generates is shown at the annotation | MYT-751 |
| Generic calls without type arguments in the editor | "Cannot infer type parameter(s) 'T'" and "'T' cannot be both 'Int' and 'Door'" came only from the compiler | The language server reports them when no argument says the type and the result does not depend on it or is not used | MYT-752 |
| Callers outside of functions | Calls in the initial value of a field and in top-level code were left out | They are listed under the field and under the file | MYT-756 |
| Inlay hints of long files | A file of 8000 lines with 400 classes took over a minute, and every other request waited | Well under a second. Two variables of the same name with different types each get the hints of their own class | MYT-756 |
| The end of a session | After `exit`, or when the editor was gone, a running search went on to its end | `exit` cancels it at once, the end of the input after a second | MYT-756 |
| Errors in the files that import an edited one | An open file showed old errors until it was edited itself | It is checked again shortly after the edit, also when it imports the file through others | MYT-756 |
| Aliases and search paths outside of the opened folder | "cannot find module" for imports that the compiler finds | No error where the server may not look | MYT-756 |

What to do when upgrading: nothing for programs. The editor may show new errors: they are those of the compiler. A folder that holds several projects shows them for files that so far borrowed the search paths of another project, and a `<SearchPath>` or `<Alias>` outside of `<Imports>` never counted for the compiler.

## Unreleased — what to do when upgrading (MYT-737 to MYT-745)

The sections below, up to "null does not reach a non-null class type", belong together. Before using this version:

* **Recompile** `.mtc` and `.mtcLib` files and rebuild exes: the bytecode format changed (it is 23 now, see above).
* **Expect new compile errors** where the program failed at run time, or gave a wrong result, before. The most frequent ones:
  * a condition that is no `bool` or `Bool`: `if (object)`, `if (isReady())` without `await`
  * a constructor without `: super(...)` when the parent has only constructors with parameters
  * an operator on a value that may be `null`; `==` and `!=` need no check
  * a `? :` whose branches have no common type, or of which one does not fit
  * a plain value where a `Promise` is asked for, and a lambda whose result does not fit its interface
  * two functions with the same name and parameter types, two fields of one name, two equal `case` labels
  * a wrong number of type arguments; `<T extends A, T extends B>` takes one
  * a variable that is read after its block or `switch`, and an `import` inside a function or a block
* **Behaviour that changed without an error:**
  * the target of `a[i++] += x` is evaluated once
  * a `switch` on an `Int` takes the case with its value
  * `(String) o` and `(string) o` of another object throw a `ClassCastException`
  * `$"{a}{b}"` joins two numbers as text
  * an object of an unloaded library throws an `IllegalStateException` when it is called
* **Windows:** the Release programs have a native stack of 8 MB, as on Linux and macOS, the Debug ones of 16 MB. Generate the project files again (premake).

## Unreleased — programs and libraries with different classes, compiled files (MYT-737, MYT-739)

| Area | Before | Now | Story |
|---|---|---|---|
| A class that a program and a `.mtcLib` both have, with the same declaration but another method body or initial value | Accepted without a word. Each side runs its own version of the methods, and a static field starts with the library's value | The build still accepts it and prints warning MT-W2003. It names the library, the classes and the source file to build both with. Two libraries that differ from each other are reported too. White space, comments and line endings do not count, and an unchanged standard library gives no warning | MYT-737 |
| Warnings in `--compile` and `--build` | MT-W2001 (unused variable) and MT-W2002 (missing `@Override`) were printed by a run only | Printed by every build, each one once, also when several files import the same file. A warning does not fail the build | MYT-737 |
| `--build --lib` when nothing seemed to change | A library was left as it was ("Compiled: 0 files") when only a file outside the project had changed, such as one from a search path | Built again when any imported file, the project's name or version, a linked package or the version of mType has changed | MYT-737 |
| Help line of a warning | `= help: help: add '@Override' ...` | `= help: add '@Override' ...` | MYT-737 |
| `mType script.mtc` | The bytecode was read as a script: "Unexpected character" | Runs the compiled script and prints what its source prints. `--run-cached` may be left out, and every option works with a `.mtc` file: `--debug`, `--profile`, `--gc-stats`, `--jit-stats`, `--benchmark`, before or after the file name | MYT-739 |
| `--run-cached` | Printed "Loading cached bytecode...", the number of instructions and classes, and "Executing bytecode..." | Prints only what the program prints. **Behaviour change** for tools that read those lines | MYT-739 |
| A compiled file in the wrong place | Running a `.mtcLib`, compiling a `.mtc` or importing one gave "Unexpected character" | The error says what the file is, and for an import where it is imported | MYT-739 |
| Damaged compiled files | A `.mtc`, a `.mtcLib` or a built program that was cut off or had a changed byte could crash mType, run for minutes, end with "bad allocation" or run wrong code. | Loading stops with one error: "Could not load app.mtc: The compiled file is damaged or incomplete: ... Compile it again." The file carries a checksum, and what the program uses as an index is checked once when it is loaded. | MYT-739 |
| Loading compiled files |  | A large `.mtc` loads about a quarter faster (20 MB: 336 instead of 467 ms), with the checks above. | MYT-739 |
| Warning MT-W2003 (other code in a library) | Reported for a class with the same code when a member had the name of an import alias, or when one of the files wrote out a default modifier (`private int x;` for `int x;`). | Neither counts as other code. | MYT-737 |

What to do when upgrading: a new MT-W2003 means that a library and the program hold different versions of a file; build both with the same one. Tools that compare the output of `--run-cached` need new expected texts.

## Unreleased — errors say where they happened (MYT-743)

| Area | Before | Now | Story |
|---|---|---|---|
| Run-time errors | Many had no place and no calls: errors of operators and native functions, exceptions the run time raises (null pointer, cast, index) | All have the place, the source line and the calls that led there. The command line prints the calls | MYT-743 |
| Stack traces of compiled (hot) code | The calls inside of it were missing: those that the JIT built into their caller, those a function made of itself, and the ones after them had the place of another line | The same lines and places as with `--no-jit`, at no cost while nothing is thrown. Two differences remain (docs/limitations.md): a function whose `return` calls itself with `int`, `float` or `bool` values runs as a loop and has one line, and a runaway recursion ends at another depth | MYT-743 |
| An exception that `await` passes on | Reported at the `await` | Reported where it was thrown. The last line of the trace, "awaited at", has the place of the `await` | MYT-743 |
| Uncaught exceptions | An exception of a class of your own lost its message: only the type was printed | Type, message, place of the `throw` and the calls | MYT-743 |
| Lines of a stack trace | Calls without arguments, constructors, lambdas and calls into a library had no place or one in another file; overloaded functions in a `.mtc` had no parameter types; the last line said `1:1` of the first import | Every line names the function and the place it was called from, in the right file. The last line names the script. **Behaviour change** for code that reads the text of `getStackTrace()` | MYT-743 |
| Errors in `async` functions | A run-time error kept its text only: no code, place or calls | All three are kept. Behind `Method.invoke` it is a `RuntimeException` with the plain message | MYT-743 |
| Programs of `--build --exe` | An uncaught error had a form of its own and named a temporary file | The same report as from source, with the names of the source files. Where the source is not there, the report leaves the source line out | MYT-743 |
| Generated code (Lombok annotations, `@Proxyable`) | A compile or run-time error in it had no place | It has the place of the annotation, or of the field or class it stands on. Generated methods get no MT-W2002 | MYT-743 |
| Compile errors without a place | `break` and `continue` outside a loop, a `case` of another type, circular field initialization, arguments that disagree about a type parameter | The place is given. A missing import is `MT-E6002: File does not exist` at the `import` | MYT-743 |
| Two fields of one name in a class (breaking) | The second replaced the first, without an error | Compile error at the second one, also for a static or `final` field beside an instance field. The editor reports it too. A field of the parent class may be declared again, as before | MYT-743 |
| Unused variables (MT-W2001) | A store to a static field (`A::on = true`) or to an imported global counted as an unused variable | No warning | MYT-743 |
| Error text of files with Windows line endings | An empty line after the source line | Gone | MYT-743 |
| Projects with a scoped name | `<Project Name="@scope/lib">` could not be built with `--lib` or `--exe`: "File does not exist: ..._mtype_bundle_@scope/lib_123.mt". | It builds; the file is `@scope/lib.mtcLib` in the output folder. | MYT-743 |
| Import of a folder | `import * from "./modules";` was reported without a place. | At the import, like a missing file. | MYT-743 |
| Errors in generated accessors | An error in a getter, setter or builder made by an annotation of the class (`@Data`, `@Getter`, `@Setter`, `@Builder`) was shown at the annotation, whichever field it was about. | At the field. An annotation on the field itself is still the place. | MYT-743 |

What to do when upgrading:

* Rename or remove the second of two fields with one name. The second one was in effect until now.
* Tools that compare the text of a stack trace need new expected texts.

Tests: fixtures for each row (names with myt743 or duplicateField), command line tests for `.mtc` files, built programs, builds and rebuilt libraries, the class fingerprint (line endings, comments, aliases, optimizer, library against program), and a language server test for duplicate fields.

## Unreleased — compiled code gives the interpreter's results, and compiles more (MYT-738)

The JIT refused to compile loops and functions of certain shapes, because programs with them went wrong. The causes are found and fixed, so the refusals are gone. Those bugs gave wrong results or crashes in other programs too, at the default settings; `--no-jit` was right.

The second part concerns both `--no-jit` and compiled code: what `finally`, `break`, `continue` and `return` do together, and values that statements left behind in memory. Its fixes are in the bytecode, so `.mtc` and `.mtcLib` files have to be built again.

| Area | Before | Now | Story |
|---|---|---|---|
| Calls of small functions from hot code | A small function that reads or writes a static field, or creates a lambda, was built into the calling loop without those parts: wrong numbers, "Instance method not found" (for example `Streams::fromIterable(xs).filter(...)` in a hot loop), or a crash | Right. Static fields are compiled now; a function with a lambda is called instead of built in | MYT-738 |
| Values from a global, a field, an iterator or a call | In compiled code, such a value used directly as an array index, as an array size or as a condition could be read from the wrong place: wrong elements, "Array index out of bounds", the wrong branch | Read right everywhere | MYT-738 |
| Array length | `while (...) { ... a.length ...; a = b; }` kept using the length of the first array | The length of the array that `a` holds | MYT-738 |
| `Float` objects | In compiled code `equals`, `lessThan` and `greaterThan` were always false, `lessThanOrEqual` and `greaterThanOrEqual` always true | Right | MYT-738 |
| For-each over a subclass of `ArrayList` | "Cannot access private field 'data' of class 'ArrayList'" once the function with the loop was compiled for an `ArrayList` | Works | MYT-738 |
| Loops that always end early | A loop inside another loop whose body always ends in a `return` or a `break` (`for (...) { for (...) { return a; } }`) could end the process with an access violation once it was compiled, in a function, at the top level or in a small function called from a loop. A text variable after the loops was enough | Right | MYT-738 |
| What is compiled | Never compiled: conditions with three or more `\|\|` or `&&` in a loop, several returns of objects from a loop, loops over global arrays, calls inside an `if` of a loop, loops with a `throw`, loops of an async function with a `return`, and code that uses `Class::field` | Compiled | MYT-738 |
| Array index and size (breaking) | `a["1"]`, `a[1.5]`, `a[true]`, `a[null]` and `new int["3"]` compiled and used the bits of the value: a random element, "bad allocation". `a[boxed]` with an `Int` did the same | An `Int` is unboxed. Any other type, and an `Int?` that is not checked for `null`, is a compile error (MT-E2007) | MYT-738 |
| Strings | A function or loop with a `+` chain of three or more parts and a string in it (`"x=" + x + ";"`) always ran interpreted | Compiled, also when it is built into its caller. A chain of more than 256 parts still runs interpreted | MYT-738 |
| Static fields | Every read and write looked the class and the field up by name | The name is looked up once, in both tiers; loading, unloading or replacing a class starts anew. A loop over static fields runs about 1.5 times as fast interpreted, and, being compiled now, about 9 times as fast as before | MYT-738 |
| `break`, `continue` and `return` around `finally` | A `break` of a loop or a `switch` inside a `try` with `finally` left the whole `try`, not only the loop. Through two nested `try` statements the outer `finally` was skipped, or the program stopped with "Local variable slot out of bounds" | `finally` runs exactly once on every way out, the innermost first | MYT-738 |
| Exceptions around `finally` | While an exception was on its way, a `try` inside the `finally` cut the `finally` short, or the exception was lost. One that a `break` or `continue` in the `finally` had dropped came back at the next `try` | The `finally` runs to its end, then the exception goes on. An exception, `return`, `break` or `continue` that leaves the `finally` itself replaces it | MYT-738 |
| Lambdas and `await` inside a `try` | The `return` of a lambda ran the `finally` around the lambda, and the program could stop with "slot index … exceeds per-frame limit". An `await` in the `try` or `catch` could leave out the `finally` | Right | MYT-738 |
| Memory after exceptions | Every exception that was caught in a function or script that went on running kept about 1.4 KB until that function returned: 2 GB after 1.5 million of them | Nothing is kept: 9 MB | MYT-738 |
| Loops after a caught exception, a for-each or a `super(...)` | Such a statement could leave a value behind, and then no later loop of the same function was compiled | Compiled | MYT-738 |
| `close()` of an iterator | A `return` out of a for-each did not close the iterator. A for-each in compiled code lost an exception that `close()` threw. A `close()` that uses `this` and has no variables of its own failed with "Local variable slot out of bounds: 0" | A `return` closes it, like the end of the loop and `break`: the value of the `return` is computed first, a `finally` in the loop runs before `close()`, one around the loop after it. An exception of `close()` reaches the script, as with `--no-jit`; `close()` runs like any method | MYT-738 |
| `+` with objects | `new String("s") + 1.5` and `point + 1.5` were typed float ("cannot assign float to string"), and with an `int` or an object on the other side they had no type at all, so `int n = point + 1;` compiled and put a text into `n`. A lambda + a number failed at run time | A `string` for every object that is no number (a `String`, a `Bool`, an object of your own class, a lambda), whatever the other side is, also with `+=` | MYT-738 |
| Operators of `Bool` and `String` objects (breaking) | `Bool + Bool`, `String - String`, `Bool * 2` compiled and failed when the line ran ("Instance method not found: add"); `true + new Bool(false)` gave the text "truefalse" | The compile error of `true + true` and `"a" - "b"` | MYT-738 |
| `+` with a value that may be `null` (breaking) | `n + 1` and `n += 1` with a `String?` or an object of a nullable type compiled and failed with "Invalid binary operation" when `n` was `null` | A compile error: check for `null` first. Beside a `string`, `null` is still a text (`"n = " + n`) | MYT-738 |
| Objects that are used in one function only | `string s = o + 1;` or `$"{o}{o}"` failed with "Invalid binary operation" when `o` was created in the same function and never left it. A class of your own named `Bool` counted as true there even when it held false. A `toString()` that stores its object in a field crashed the program later | Where an object is created makes no difference | MYT-738 |
| `--jit-stats` | A function that failed while it was compiled had no reason | Every failure names the instruction | MYT-738 |
| JIT debugging |  | `--jit-threshold=N` and `--osr-threshold=N` set after how many calls or iterations code is compiled; with 2 and 3 nearly all of a program runs compiled (website, Architecture / JIT) | MYT-738 |
| `mType --help` | `--jit-threshold=N` and `--osr-threshold=N` were missing. | Listed, also in the CLI reference. | MYT-738 |

What to do when upgrading:

* **Expect a new compile error** where the text of an object `+` something goes to a variable, parameter or result of another type, `Object` included. Declare it `string`.
* **Expect a new compile error** where a side of `+` may be `null` and the other is no `string`. Check it for `null`, or start with a string: `"" + n + 1`.
* An iterator with a `close()` now gets that call also when a `return` leaves the loop.
* **Expect a new compile error** where an array index or size is not an `int` or `Int`. Convert it (`a[(int) f]`), or check the `Int?` for `null` first.
* A hot loop that calls a small function with static fields can still be slower than before: it was fast because it skipped them.

The note in docs/limitations.md that some stream pipelines can hang in compiled code (MYT-254) is removed: pipelines of 1 to 64 elements were run with their loops compiled, and none hangs.

Tests: 113 new ones in both tiers (names start with "MYT-738"), among them the code editor that was written in mType, run without a window; the whole test suite with `--jit-threshold=2 --osr-threshold=3`.

## Unreleased — assignments, switch and match, operators on boxes, interpolated strings (follow-ups of MYT-738)

| Area | Before | Now |
|---|---|---|
| Compound assignment | `target op= value` evaluated its target twice, once to read and once to store: `a[i++] += 7` left `i` at 2 and changed another element, `next().total += 1` called `next` twice. | The target is evaluated once, before the value, as in Java and C#: `+=`, `-=`, `*=`, `/=` and `%=` on fields, array elements of any shape and fields of elements, in functions, lambdas and async code. An `Int` as the index is unboxed once (`a[next()] += 1`). Plain targets (`x`, `this.x`, `a[i]`, `m[i][j + 1]`) compile to the same instructions as before. **Behaviour change** for code that relied on the second evaluation |
| Assignment as a value | `y = (row[i()].v = f())` called `f` before `i`, while the same assignment as a statement called `i` first | The target is evaluated before the value in both |
| Assignment as a value | `int y = (a[i] = 5)`, `a = b[0] = c[0] = 9`, `print(Counter::n = 3)` and `print(super.v = 4)` gave `null` or a wrong value: the store left nothing to read | The value of an assignment is the value that was stored, whatever the target |
| Assignment as a value | An assignment had no type: `string s = (count = 5);` compiled and put an `int` into a `string` | It has the type of its target, so this is a compile error. An assignment of a value that may be null counts as nullable. (breaking) |
| `for` | An assignment to an array element or a static field as the update (`for (...; a[0] += 1)`) broke the loop at run time ("Local variable slot out of bounds") | Works |
| `++` and `--` | `points[i].x++` on an array of value objects and `super.count++` were compile errors, although `points[i].x += 1` and `super.count += 1` worked | Both work, prefix and postfix |
| `switch`, `match` | A box never matched a primitive label: `switch (new Int(2)) { case 2: }` ran `default`. The same for `Bool` and `Float`, for a box as the label, and for a `float` with an `int` label | A label matches when `value == label` is true: a box matches the primitive it holds, an `int` the same `float`. **Behaviour change**: such a `switch` now takes the case it names |
| `switch`, `match` | - | A value that is null matches `case null` and nothing else, so without that label `default` runs. There is no exception |
| `switch`, `match` | A label that can never match was refused only between two primitives, and never in a `match`: `switch (new Int(2)) { case "two": }` compiled | The rule of `==` for every label: a string on an `Int`, a number or a string on an `Object` or a `T`, a class on an unrelated class are compile errors, located at the label. (breaking) |
| `match` | `case limit -> { ... }` with a variable as the pattern was read as a lambda and did not parse | A variable, or any expression without an assignment, is a value pattern |
| Language server | The call hierarchy listed the calls in the target of a compound assignment twice | Once |
| `switch` | A variable declared in a `switch` with string labels stayed declared after it: a second `int n` in the same function was "already defined", and at the top level the code after the `switch` could read it | The body of every `switch` is a scope of its own. Code that read such a variable after the `switch` no longer compiles. (breaking) |
| `switch`, `match` | Two equal labels compiled and the second one was dead code; of two `default` a `switch` ran the last and a `match` the first | Compile errors at the second one, which say where the first is: "Duplicate case label: the case on line 4, column 18 has the same value", "Duplicate 'default': the first one is on line 8, column 13". Labels are compared as the `switch` compares them, so `1` and `1.0` are equal. Only literals and `null` are compared, not variables and constants, whose value the compiler does not know. (breaking) |
| `super.field` | It had no type: `bool b = super.v;` compiled and put an `int` into a `bool`, and an assignment to it was not checked | It has the type, class and nullability its field is declared with, for reading, assigning, compound assignment and as a value, with the null checks of `this.field`. (breaking) |
| `==`, `!=` | A null `Int?` compared with a primitive failed at run time: "Cannot call method 'equals' on null object" | A comparison never fails: null equals only null, for `Int`, `Float`, `Bool` and `String`, on both sides. `n == 2` is false and `n != 2` is true for a null `n`. **Behaviour change** for code that caught the exception |
| Operators | `n + 1`, `n < 2`, `n += 1` with an `Int?` and `s + "x"` with a `String?` compiled and failed at run time with the name of a method nobody called | A compile error as for a method call on it: "Cannot apply '<' to a nullable operand. Add a null check (if (x != null) { ... }) or change the operand's declared type to non-nullable." (breaking) |
| Lambda | `by -> x += by` and `v -> total = v` were "Invalid assignment target"; only a block could assign | An assignment or a compound assignment can be the body: the value for an interface that returns one, a statement for a `void` one |
| JIT | A function or a loop with `?.` was never compiled to machine code | It is. The same holds for a `switch` on a box and for `==` between a box and a primitive; without the JIT a comparison of two boxes takes less than half the time |
| Language server | - | Reports equal literal labels and a second `default`, in the words of the compiler |
| Documentation | Examples that did not compile, such as `Box<string>` | Corrected in the pages on primitives, classes, native interop, math, JSON, net and mtest |
| Interpolated strings | `$"{a}{b}"` added its parts when no text stood between them: `$"{1}{2}"` was `3`, two `Int` objects were added, two `bool` or two arrays were a compile error. A nullable first part (`$"{user.title} {user.age}"`) failed when it was null | The parts are always joined as text, in any place and of any type, and null reads `null`: `$"{1}{2}"` is `12`. A `+` that is written inside a hole keeps its rules. **Behaviour change** for strings that relied on the addition |
| Interpolated strings | An interpolated string inside a hole of another one (`$"{ok ? $"{n} items" : "none"}"`) did not parse | Works, to any depth |
| `super.method()` | The call had no type: `bool b = super.count();` compiled and put an `int` into a `bool` | It has the type of the parent's method that is called, with overloads, generic parents and `?`, and the checks of `this.method()`. The result of a `void` method is no value. (breaking) |
| Value objects | `v.x = (v.y = 3)` lost the change of `y`: the object was read before the value and stored back after it. The same for `v.x += (v.y = 3)`, for fields of fields, and for a function call in the value that changes the same object | The value is evaluated first, then the object changes, so both changes stay. **Behaviour change** |
| Constructors, `super.method()` | A local that is first assigned inside an expression, and `this.row[i++] += 4`, gave wrong results or "Invalid array type" in a constructor and in a method called through `super` | Works as in every other method |
| `final` | A lambda could assign a `final` local variable of the function around it, and changed only its own copy. A `final` variable of the top level was refused only when the assignment ran | Compile errors, for `=`, `+=`, `++`, the fields of a value object and methods that change it: "Cannot reassign final local variable 'x'", "Cannot assign to final variable 'x'". (breaking) |
| `switch` | A variable declared in one case could be read in another one that had not assigned it, and was `null` or held an old value, also as an `int` | A compile error at the read: "Variable 'n' of type 'int' is read before it is assigned: another case of the switch declares it." Assigning it first is allowed, as in Java. A local that is declared by its first assignment without a type (`n = 2;`) is known in its own case only, so each case may give the name another type. (breaking) |
| Blocks | A variable declared in a `{ ... }` block or an arm of a `match` inside a function stayed declared after it; at the top level it did not. Two cases in braces could not both declare `int n` | A block and an arm are scopes of their own everywhere. Code that read such a variable after the block no longer compiles. (breaking) |
| Language server | - | Reports the variable of another case in the words of the compiler, and no error for nested interpolated strings and lambdas as branches |

What to do when upgrading:

* Look for compound assignments whose target has a side effect (`a[i++] += x`, `next().v += x`). The side effect now happens once. Code that corrected for the second one must drop the correction.
* A `switch` or `match` on an `Int`, `Float` or `Bool` object that always ran `default` now runs the case with that value.
* "Switch case value of type string cannot match a switch on Object" (or on `T`): the label never matched. Cast the value first (`switch ((String) value)`) or use a type pattern (`case String s ->`).
* "Type mismatch: cannot assign int to string" at `string s = (count = 5);`: the variable got the `int`. Convert the value.
* "Variable 'n' is not defined" after a `switch` on a string: declare the variable before the `switch`.
* "Duplicate case label" and "Duplicate 'default'": remove the label that never ran. Of two `default` in a `switch` that was the first one, in a `match` the second one.
* A type error at `super.field`: the value never had the declared type. Convert it, or check it for null as for `this.field`.
* "Cannot apply '+' to a nullable operand": check the operand first (`if (n != null) { ... }`), or declare it without `?` when it is never null. `==` and `!=` need no check.
* A `catch` around a comparison with a null box no longer runs; test for null instead.
* An interpolated string that added two numbers (`$"{a}{b}"`): write the sum in one hole, `$"{a + b}"`.
* A type error at `super.method()`: the value never had the declared type. Convert it, or check it for null as for `this.method()`.
* "Cannot reassign final local variable" and "Cannot assign to final variable": remove `final`, or give the lambda or function a variable of its own.
* "another case of the switch declares it": assign the variable in this case first, or declare it before the `switch`.
* "Variable 'n' is not defined" after a block: declare the variable before the block.

Tests: 112 new engine tests, 17 of them also from a `.mtc` file, and 7 language server tests.

## Unreleased — type parameters, casts, lambdas, overloads, conditions (MYT-740, MYT-741, MYT-744)

| Area | Before | Now | Story |
|---|---|---|---|
| Several bounds of a type parameter | `class Label<T extends Named, T extends Sized>` counted as two type parameters: it was used as `Label<Box, Box>`, and `Label<Box>` was refused. | One type parameter with both bounds: `Label<Box>`. Reflection lists one type parameter whose `getBounds()` has both. **Behaviour change (breaking)**: write the type argument once. | MYT-740 |
| Type parameter declared twice | `<T, T>`, `<T extends A, T>`, `<T extends A, U, T extends B>` and the same bound twice compiled. | Compile error at the second name; it shows how several bounds are written. | MYT-740 |
| Type parameter of an interface method | `interface Shape<T> { function <T> map(T x): T; }` compiled, although a class may not do that. | Compile error, as in a class. | MYT-740 |
| Number of type arguments | Checked in `new` and `implements` only: `Box<Int, Int>? b = null;`, `Map<Int>` as a parameter, `extends Box<Int, Int>` and `Apple<Int>` for a class without type parameters compiled. | Checked wherever a type is written. **Behaviour change**. | MYT-740 |
| Editor | A wrong number of type arguments was not reported. On a value of `T extends A, T extends B` only the members of A were offered. | Both work as in the compiler: completion, hover, go to definition, signature help and unknown-field errors look at every bound. | MYT-740 |
| Casts in generic code | `(Pair<Num, T>) o` compared only the class, so a `Pair<Tag, T>` passed; `(T[]) o` always failed; `(Box<T>) o` took `T` for a class when a class had that name. | Type parameters stand for their type arguments, as in `isClassOf`: a wrong object throws `ClassCastException`. A raw cast (`(Pair) o`) compares only the class. **Behaviour change** | MYT-741 |
| Casts with `Promise` or an unknown type argument | One type argument that was not known at run time, and any `Promise<...>`, switched the comparison of all of them off. | `Promise` is known. Only the unknown argument is passed over. **Behaviour change** | MYT-741 |
| Casts to `T` where `T` is not known | In a generic method called on an interface without type arguments, `(T) o` could be compared with the `T` of another function that was still running. | Only the running function's own `T` counts; if it is not known, the value is left as it is. | MYT-741 |
| Returning a cast to an array | `return (Apple[]) o;` was refused: "expected Apple[] but got object". | It compiles. | MYT-741 |
| Speed |  | Casts to generic types take about half the time or less. | MYT-741 |
| `x isClassOf Dog ? a : b` | Did not compile: the `?` was read as part of the type (`Dog?`). It needed parentheses | A conditional expression. A `?` that no operand follows still belongs to the type | MYT-741 |
| `(String) o` and `(string) o` for an object that is no `String` (**Behaviour change**) | Gave a text: `(String) o` made a new `String` of an `Int`, and `(string) o` called `toString()` or gave `<object>` | `ClassCastException`, as for every other class and as documented | MYT-741 |
| `(Int) o`, `(Float) o` and `(Bool) o` for an object of another class | Failed with a message of their own ("Cannot cast value object to float") | The same message as for every other class: "Cannot cast Int to Float: ..." | MYT-741 |
| Lambdas for a method that returns a `Promise` | The result was not checked: `Step s = n -> new Int(n);` compiled for `run(int n): Promise<Int>`, and `await` failed later. A correct lambda was refused for `Promise<ArrayList<Int>>`, `Promise<Int[]>` and `Promise<void>`. | Checked like the return value of a method: return a promise, or make the lambda `async`. **Behaviour change (breaking)** | MYT-744 |
| Values for a `Promise` | `Promise<Int> p = new Int(5);` compiled, as did a function without `async` that returned the value, an argument, a field and an array element. | Compile error: only an `async` body makes a promise of its value. **Behaviour change (breaking)** | MYT-744 |
| `async` lambda for a method without a promise | `Num n = async x -> x;` compiled for `run(int x): Int`; the caller got a promise. | Compile error, except for a `void` method and one that returns `Object`. **Behaviour change** | MYT-744 |
| `return 5;` where nothing is returned | Compiled in an `async` function with `Promise<void>` and in the block of a lambda for a `void` method; the value was lost. | Compile error, as in a `void` function. **Behaviour change** | MYT-744 |
| Function that returns `Promise<void>` without `async` and without a `return` | Compiled; the call ran on into the code behind the function. | Compile error. | MYT-744 |
| `async` lambda for `Promise<void>` | `async n -> print(n)` was refused. | It compiles, as for a `void` method. | MYT-744 |
| Lambda where no lambda fits | Only a declaration checked the target: `use(() -> 5)` for a method with one parameter, an assignment, a field, an array element and a `return` compiled and failed at the call; `Zed zed = n -> 5;` compiled for a class, as did an array, a `Promise` and a type parameter. | Compile error at the lambda in every place. `Object` still takes any lambda. **Behaviour change** | MYT-744 |
| Parameters of a lambda in generic code | `return v -> v.nope();` as an `Fn<T>`, and the same in a field, compiled: the parameters had no type. | They have the types of the interface method, as in a declaration. **Behaviour change** | MYT-744 |
| Overloads and lambdas | A lambda argument had no type: `go(x -> x + 1)` with `go(Num f)` and `go(Zero f)` had "no matching overload", also with explicit type arguments. | The number of the lambda's parameters chooses. When two interfaces fit, the call is ambiguous. | MYT-744 |
| Constructors and lambdas | `new Runner(x -> x)` ran the first constructor when several could take a lambda, also one whose interface has another number of parameters. | Chosen like an overload: a constructor the lambda does not fit is passed over; two that fit are an error. **Behaviour change** | MYT-744 |
| Overloaded generic functions | With several overloads that all have type parameters, the one declared last ran, whatever the arguments were. `either(5)` with `either(Box<Int> b)` and `<T> either(T v)` had no matching overload. An `Apple[]` went to an overload for `Object` or was refused. | The arguments choose, in functions, methods, static methods and constructors. Overloads with type parameters are looked at when none of the others fits; an array fits an array parameter of its own type or of a type parameter; a literal fits every array type that takes its elements. **Behaviour change** | MYT-744 |
| Explicit type arguments of an overloaded function | `process<Box<Bool>>(boxOfBool)` for `<T> process(Box<T> b)` compiled when `process` was overloaded. | Checked as for a single function: write `process<Bool>(boxOfBool)`. **Behaviour change** | MYT-744 |
| Cast of a lambda | `(Num) (x -> x)` failed when it ran: "Cannot cast primitive type to Num". | It names the interface the lambda is for, and chooses between overloads. A cast of a `Num` to `Num`, to an interface it extends or to `Object` works for a lambda too. | MYT-744 |
| Result of an overloaded method | A call had the result type of the overload declared last: `int i = Pick::f(1);` was refused ("cannot assign string to int") when `f(string): string` came after `f(int): int`, and `Apple a = Pick::find(1);` compiled although that overload returns `Apple?`. | The type of the overload that runs. **Behaviour change** for results that can be null. | MYT-744 |
| Result of a generic function | `Pear p = same<Apple>(new Apple());` compiled for `<T> same(T value): T`, as did a `return` or an array element: the result had no type. Passed on to an overloaded function it had "no matching overload". | The result has the type its type argument gives. **Behaviour change** | MYT-744 |
| Calls of library functions | A call of a function, or of a generic static method, from a `.mtcLib` was not checked: a wrong argument, a wrong number of them, null for a non-null parameter or a lambda with a wrong result compiled. `half(3)` for a `float` parameter failed when it ran, and `<T>` was not known inside the function: `o isClassOf Box<T>` was false. | Checked, converted and bound like a call of the program's own function. **Behaviour change** | MYT-744 |
| Editor: overloaded calls | Completion after `Pick::find("x").` offered the members of the first overload with one parameter. | The arguments choose the overload, as in the compiler. | MYT-744 |
| Type parameters with the same name | In `class Use<T>`, with a `Box<Int> box`: `Int x = box.with<T>(t).item;` compiled, although the value is a `T`, and the right `T x = ...` was refused. An argument or a field value of type `T` was not checked: `box.set(t)` compiled. | The `T` written in a call is the caller's. Results, fields of results, arguments and values stored are checked with it, also through inherited methods and interfaces. **Behaviour change** | MYT-744 |
| `Promise` in the methods of an interface | `List<Promise<Int>> l; l.add(new Int(1));` and `Int i = l.get(0);` compiled. | Checked as for a class. **Behaviour change** | MYT-744 |
| Conditional expression: what each branch may be | The type of the first branch counted: `Cat c = b ? new Cat() : new Dog();` compiled, as did a wrong return value, argument, field, array element or lambda result. | Each branch is checked, and an error is reported at that branch. **Behaviour change** | MYT-744 |
| Conditional expression: its type | `b ? 1 : box` with an `Int box` was not unboxed: `a[b ? 1 : box]` read a wrong index, `q++` on such a variable failed. `(b ? new Dog() : new Cat())` had the type of the first branch. | A primitive and its wrapper give the primitive, two kinds of numbers a `float`, `null` and a primitive the wrapper, two classes their common superclass or interface. | MYT-744 |
| Conditional expression without a common type | `print(b ? 1 : "a")` compiled. | Compile error: a primitive has no type in common with another primitive (numbers aside) or with a class. **Behaviour change** | MYT-744 |
| Conditional expression with a constant condition | Only the branch taken was looked at: `true ? 1 : 2.5` was an `int`. | Both branches count: it is a `float`. | MYT-744 |
| Lambdas in a conditional expression | A lambda needed parentheses there and was not checked against the interface. | `Op op = b ? x -> x + 1 : x -> x * 2;` compiles and is checked. | MYT-744 |
| Result of a generic function whose type arguments are inferred | Not known before the call was compiled: `a[same(box)]` with an `Int box` read a wrong index, `return same(new Dog());` compiled in a function that returns `string`, and `cats[0] = same(new Dog())` stored a `Dog`. | Known, checked and unboxed as with explicit type arguments. **Behaviour change** | MYT-744 |
| Editor: `(b ? x : y).` | Completion offered the members of the first branch. | The members of the type that both have in common, as in the compiler. | MYT-744 |
| Interface that inherits its method | `interface Child extends Num { }` took no lambda: "has 0 methods". | An interface with one method, own and inherited ones together, takes a lambda. A method that is declared again, or inherited twice with the same types, counts once. With an own and an inherited method it has two, which the message says. | MYT-744 |
| Editor: hints in a lambda for such an interface | None. | The types of the inherited method, with the type arguments of the `extends` clauses. | MYT-744 |
| Generic parent without type arguments | `class IntBox extends Box { }` and `interface Same extends Pair { }` compiled; inherited members had the type `T` that nothing binds. | Compile error, as for `implements`. **Behaviour change** | MYT-744 |
| Type parameter of a class in its static members | `static T? last` and `static function make(): Box<T>` compiled, although no object binds `T` there. | Compile error in the signature and the body. A static method declares its own type parameter. **Behaviour change** | MYT-744 |
| A lambda in an `Object` | `(Num) object` failed for every lambda ("Cannot cast primitive type to Num") and `object isClassOf Num` was false. | A lambda keeps the interface it was made for, with its type arguments: the cast, `isClassOf` and `Class.isInstance` answer for it as for an object. A lambda made where only an `Object` is asked for has none. `getClass()` still gives the one `lambda` class. | MYT-744 |
| Reflection: a lambda as an argument or field value | Any lambda was taken for any functional interface, and failed or gave a wrong result when it was called. | It has to be one for that interface, or one made for none; else an `IllegalArgumentException`. **Behaviour change** | MYT-744 |
| Lambda returned by a lambda in generic code | `return n -> (x -> x.nope());` as an `Fn<Int, Fn<T, T>>` compiled: `x` had no type. | `x` is a `T`, as in a lambda the method itself returns. **Behaviour change** | MYT-744 |
| Array literals and overloads | `canvas.draw([new Circle(), new Square()])` and `canvas.draw([])` had "no matching overload" when `draw` is overloaded: only a literal whose elements have one class was given a type. | The elements choose: every element must fit the element type of the parameter, and the most specific such overload runs. `[]` fits every array parameter, so it is ambiguous between two; assign it to a typed variable first. `null` may stand anywhere in a literal of objects (`[null, new Circle()]` was refused), and in one for an `Int[]` parameter. **Behaviour change**: a literal that fits `Object[]` and a nearer type now runs the nearer one. | MYT-744 |
| Array variables and overloads | A `Dog[]` chose an overload with a `Pet[]` or `Object[]` parameter, and the check of the argument then refused the call. | It chooses only an overload with `Dog[]`, `T[]` or `Object`; arrays are invariant. | MYT-744 |
| Arrays of generic types and overloads | A `List<Int>[]` argument fitted no overloaded method: the parameter was taken for an interface named `List<Int>[]`. | It works, in methods as in functions. | MYT-744 |
| Calls of an abstract method without `this.` | `area("x")` for `abstract function area(int n)` compiled inside the class; `put(3)` for a `float` or an `Int` parameter passed the int. | Checked and converted like `this.area(...)`, also for a method that an ancestor declares. **Behaviour change** | MYT-744 |
| Overloaded methods of a library class | Calls were checked against the overload declared first: a correct call was refused, or its arguments were converted for the wrong overload. | Checked against the overload that was chosen, for instance, static and `super` calls, also in a built program. | MYT-744 |
| Overrides in generic classes | `put(V)` of `Mid<V> extends Bag<V>` did not run for a call through a `Bag<Apple>` when the object's class was below `Mid` and declared another `put` with one parameter: `Bag`'s own method ran, or, where that is abstract, the program ran again from its start. | The override runs. | MYT-732 |
| Overloads with a `U?` parameter | `add(U? x)` of a generic class took no object when `add` was overloaded. | It takes what `add(U x)` takes, and `null`. | MYT-744 |
| Match patterns with type arguments | `case Box<Int> b ->` was read as two comparisons and reported as "cannot match bool". | The error says that a type pattern takes no type arguments. | MYT-744 |
| Lambda errors | The message named the interface without its type arguments. | It names `Fn<Int>`. | MYT-744 |
| `switch` whose paths all return | Refused with "must return a value on all code paths" when a `case` shares the body of the next one or runs into it. | Accepted. A `switch` that a `break` leaves before the `return` compiled, and ran on into the code behind the function; that is a compile error now. **Behaviour change** | MYT-744 |
| Classes and interfaces with a name of one letter | A result, a parameter or a variable of such a type counted as a type parameter: `p.me("a").f + 3` failed when it ran, and a `B` was accepted for an `A`. | They are types like any other. **Behaviour change** where the types differ. | MYT-608 |
| Values of a type parameter | `this.take(x)` with a `T x` compiled for a parameter of any class, such as `String`. | A `T` is an `Object`, or what its bound says. **Behaviour change** | MYT-744 |
| Conditions | An object, a promise, a string, a number and a `T` compiled as the condition of `if`, `while`, `do`, `for` and `?:` and as an operand of `!`, `&&` and `\|\|`, and most of them were always true: `if (isReady())` without `await` always ran. A `Bool?` failed when it was null. | A condition is a `bool` or a `Bool`; anything else, and a `Bool?` that is not checked for null, is a compile error that says what to write. **Behaviour change (breaking)** | MYT-744 |
| Primitives in `Int`, `Float`, `Bool` and `String` slots | A field with an initial value, a stored constructor parameter, `return this.count;`, the result of a lambda and the elements of a literal kept the plain number: `score.points isClassOf Comparable` was false. | They hold the object, as a variable does. | MYT-649 |
| `print` of a null `Int?`, `Float?` or `Bool?` | `print(map.get("none"))` failed with "Cannot call method 'getValue' on null object". | It prints `null`. | MYT-649 |
| `++`, `--` and `-` | On an `Int` or a `Float` they compiled and failed when they ran; `int c = a--;` was refused. On a string or an object they failed when they ran. | They work on an `Int` and a `Float`; on anything else, and on an `Int?` that is not checked for null, they are a compile error. | MYT-632 |
| The parent's constructor | A constructor without `: super(...)`, and a class that declares none, compiled when the parent has only constructors with parameters. The parent's constructor did not run: its fields kept `null`, also those of a type without `?`. | That is a compile error at the constructor or the class, for parents from a library, generic parents and exceptions too, and in the editor. `@Data` leaves its constructor out in such a class when there is another one. **Behaviour change (breaking)** | MYT-744 |
| `this(...)` | A constructor that starts with it ran the parent's constructor and the initial values of the fields twice; with a `final` field that has an initial value it failed. | They run once, in the constructor that `this(...)` calls. `: super(...)` beside it is a compile error. **Behaviour change** | MYT-744 |
| Editor: overloaded calls | An argument with an operator or `?:` (`pick(1 + 2)`, `pick(ok ? "a" : "b")`) had no type, so completion offered the members of the first overload. | The argument's type chooses, as in the compiler. | MYT-744 |

What to do when upgrading:

* MYT-744: where a value is given for a promise, add `async` to the function or lambda, or call an `async` function that returns it.
* MYT-741: a cast in generic code that passed with an object of other type arguments now throws. Where any type argument is meant, cast to the raw class: `List<T> that = (List) other;`. The collections' `equals` and `Stream.sorted()` do so. Recompile `.mtc` files to get the new checks.
* MYT-744: a conditional expression whose branches have no common type does not compile. Give both the same type, for example `b ? "1" : "a"`, or use `if`. In generic code, a value of type `T` needs a cast where another type is asked for: `(Int) value`.
* MYT-744: `extends Box` for a generic `Box` needs its type arguments: `extends Box<Int>`, or `extends Box<Object>` where any value is meant. A static method that names the type parameter of its class needs its own: `static function <V> of(V value): Box<V>`.
* MYT-740: a class, interface or function with `<T extends A, T extends B>` takes one type argument. Recompile `.mtc` and `.mtcLib` files that declare one: files made before still say two.
* MYT-744: calls of library functions and the results of generic and overloaded functions are now checked. Where such a call stops compiling, the value had another type than the one it was used as; the message names both. In `process<Box<Bool>>(boxOfBool)` for `<T> process(Box<T> b)` the type argument is `Bool`.
* "needs ': super(...)'": write `constructor(int size) : super(size) { ... }`, or give the parent a constructor without parameters.
* The arguments of `this(...)` are evaluated before the fields have their initial values, as those of `super(...)` are: write a literal or a static field there, not a field of the object.
* Conditions: write `x != null`, `n != 0`, `s != ""` or `await f()`. For a `Bool? b` write `b == true`, or check it for `null` first.
* A `T` passed to a parameter of a class: declare the bound (`T extends Item`) or cast.
* `[]` passed to a method with several array overloads: `Shape[] none = []; canvas.draw(none);`.
* Where a cast was used to make text of any object, write `o.toString()` or `$"{o}"`. `(string) 5` and the other casts from primitives are unchanged.

Tests: new fixtures in the suites generics, cast, lambda, await, overloading, class, library and null safety, in both tiers and, where bytecode is involved, through `.mtc`, `.mtcLib` and exe; language server tests for type argument counts, several bounds, overloaded calls, array literals and missing `super(...)`.

## Unreleased — very large source (MYT-742)

Large programs and long chains of calls compile in the time their size suggests, and what killed the compiler at some size works.

| Area | Before | Now | Story |
|---|---|---|---|
| Large programs | compile time grew with the cube of the number of functions and methods: 800 files of classes and functions took 13 to 25 seconds, 4000 small classes in one file 5 minutes | it grows with their number: 0.5 seconds and 1.6 seconds | MYT-742 |
| Chains of calls | each `.map(...)` of a stream pipeline doubled the compile time or more: 10 took 7 seconds, 12 over a minute. The same for calls on an interface, on `this`, and for nested calls of overloaded methods | 100 take 0.2 seconds, and the longest chain the compiler accepts (390 calls) less than a second | MYT-742 |
| Chains of imports | about 900 files that each import the next one ended the compiler with a native stack overflow; 100 to 150 were enough when one of them had an error. The language server ended at 8000 | any number, and the error is reported at its place | MYT-742 |
| Large `switch` over strings | 127 or more cases: `error[MT-E9000]: instruction has 256 operands; at most 255 are supported` | any number of cases | MYT-742 |
| Classes with many `int` fields | the same error from 254 fields on, for a class with only `int` fields | any number | MYT-742 |
| `@Data` and `@ToString` on classes with many fields | about 900 fields ended the compiler with a native stack overflow | any number | MYT-742 |
| Fields without an initializer | an `int`, `float`, `bool` or `string` field held null when compiled code (JIT), a plugin or the host created the object: `row.n == 0` was false, and `sum + row.n` failed with "Invalid binary operation" after some hundred rounds of a loop | 0, 0.0, false or "", as in the interpreter | MYT-742 |
| Deep inheritance (**behaviour change**) | a class lost the fields and methods of its 21st ancestor, and chains of 30 classes or 20 interfaces were "circular" | classes and interfaces can have 100 levels above them; more is one compile error, "Inheritance chain exceeds maximum depth of 100 levels", in whatever order they are declared | MYT-742 |
| "Circular inheritance" without a circle | reported for names that grow from parent to child (`Shape`, `ShapeBox`, ...), an interface with many parents, and interfaces that meet again further up | only a real circle is reported | MYT-742 |
| Programs with 8000 interfaces | the first ones were forgotten | any number | MYT-742 |
| Unimplemented abstract methods (**behaviour change**) | a class declared before its parents could miss an abstract method of its grandparent: `class X extends M { } abstract class M extends T { } abstract class T { public abstract function g(): void; }` compiled, and `new X().g()` did nothing | compile error "Concrete class 'X' must implement all abstract methods: g", in whatever order the classes are declared | MYT-742 |
| Abstract overloads (**behaviour change**) | a class that implemented `scale(int)` could leave out `scale(int, int)`, and calling it ran the program again from its start; one that implemented `put(int)` could leave out `put(string)`, and `put("a")` ran `put(int)` with the string | the same compile error, which names the overload: "Concrete class 'Dot' must implement all abstract methods: put(string)" | MYT-742 |
| Language server: abstract methods | did not report abstract methods that a class leaves out | the compiler's error, in the editor | MYT-742 |
| Language server: interfaces | "must implement interface method" on valid classes whose method differs from the interface only in `?` (`take(Apple? x)` for `take(Apple x)`, `last(): Apple` for `last(): Apple?`), and the quick fix offered a second method that does not compile | accepted, as by the compiler; a method that is too narrow is still reported | MYT-742 |
| Language server: imports in comments | `// ... import * from "x.mt"` was "cannot find module 'x.mt'" | ignored | MYT-742 |
| `@Override` through interfaces | refused ("does not override any method") when the method comes from an interface that the implemented one extends: `interface Texts extends Source<String> { }`, `class Words implements Texts { @Override public function next(String last): String ... }` | accepted, however far up the interface is | MYT-742 |
| Objects that keep themselves | a local object whose constructor stores `this` (in a static field, an array, another object, a lambda), or whose `toString()` does so when `"" + p` or `$"{p}"` calls it, could end the program with an access violation, with and without the JIT | works: only objects whose constructor just copies its parameters to fields live on the stack | MYT-742 |
| `super` far up | `super.field` failed with more than 20 ancestors ("not found in parent class chain") and `super.method()` with more than 64, both at run time | both reach every ancestor | MYT-742 |
| Interfaces far up | a method asked for by an interface more than 20 levels up could be left out, and the call failed at run time; a generic interface more than 32 levels up was no supertype | both work for the 100 levels a type may have | MYT-742 |
| Interfaces that meet again at every level | each level doubled the time to compile an overloaded call: 8 seconds for 20 levels | no measurable time | MYT-742 |
| `@Override` of a grandparent's method | refused ("does not override any method") when the class was declared before its parents | accepted | MYT-742 |
| Imports inside a function, a branch or a block (**behaviour change**) | accepted, and imported before the program ran whatever the branch | compile error "import is only allowed at the top level of a file" | MYT-742 |
| `import lib` in a script run without a project | `error[MT-E9000]: canonical: The system cannot find the file specified` | "Cannot import library 'x' here: only a project build links libraries", at the import | MYT-742 |
| `--build` with an unknown option (**behaviour change**) | ignored: `--build --mtcLib` built plain `.mtc` files | "Error: --build has no option '--mtcLib'; it takes --lib, --exe and --gui.", exit code 1 | MYT-742 |
| `--build` of many files | parsed an imported file again for each file that reaches it | parses it once: 12 to 15 percent faster | MYT-742 |
| "Code is chained or nested too deeply" (MT-E0005) | advised local variables | also advises a `switch` instead of a long `else if` chain (about 260 are accepted) | MYT-742 |
| Functions declared twice | Two functions with one name and the same parameter types, in one file or in two imported files, compiled: every call ran the one compiled last. So did `<A> f(A a)` beside `<A, B> f(A a)`. | Compile error MT-E0004 at the second one, naming the first, as for classes and methods. Private functions count too. **Behaviour change (breaking)** | MYT-742 |
| Editor: functions declared twice |  | Reported at the declaration, or at the import that brings the second one. | MYT-742 |
| Editor: large files | While a file of several MB was read for the workspace index, a request that needs the index waited, and every request behind it: 100 seconds for one of 5.8 MB. Opening it took more than two minutes. | Requests are answered meanwhile. The time no longer grows with the square of the size: that file is indexed in about 2 seconds and opens in 12. | MYT-742 |

What to do when upgrading: a concrete class that now fails with "must implement all abstract methods" never had that method; implement it, or make the class abstract. Move an import out of a function or a block to the top of its file: it was never conditional. A script that calls `mType --build` with an option it does not have now fails; remove the option. Rename one of two functions that have the same name and parameter types, or delete the copy: the error names both places, and the one that ran before is the one compiled last.

Tests: chains of 1200 imports (also with a syntax error and a type error in the last file) and of 1500 in the language server, pipelines and files with 4000 functions compiled in time that grows with their size, string switches of 126 to 300 cases, classes of 253 to 900 fields, both also in a library that another program uses, parents declared after their children, classes, generic classes and interfaces with 100 levels above them, objects with default fields created in compiled loops; all with and without the JIT, and from `.mtc` where bytecode is involved.

## Unreleased — compiled calls, collections and reflection are faster (MYT-745)

The correctness fixes of MYT-661 to MYT-732 had made nine benchmarks 3 to 9 % slower with the JIT. This takes the cost back without giving up a check; no program gives another result. The numbers are in docs/bench-baseline.md.

| Area | Before | Now | Story |
|---|---|---|---|
| Calls of compiled functions and methods | A call of a function that handles objects or strings prepared and cleaned at least 352 value slots, whatever the function used | Only the slots the function uses. Small functions that are called often gain most | MYT-745 |
| Fields and methods on several classes | Compiled code looked the cache of the call or field up in a table on every use | The code has the cache's address | MYT-745 |
| `HashMap`, `LinkedHashMap`, `HashSet` | Each entry had room for every kind of key at once (number, text, fields of a value class) and for the key object | An entry holds its key and nothing else | MYT-745 |
| `Field.set` | Built the text of its error message on every call | Only when it refuses the value | MYT-745 |
| Calls of lambdas | Every call went through the handling of `toString`, `equals`, `hashCode` and `getClass` first | Only a call that names one of them does | MYT-745 |
| Field reads and writes in interpreted code | A class that used its own private or protected field went through the full access check each time | Answered by one comparison. What is refused, and the message, are the same | MYT-745 |
| `--jit-stats` |  | Shows "Frame escapes" if the JIT refused code that would reach outside its frame. It should never appear; please report it if it does | MYT-745 |
| Functions with several hundred local variables, or with an expression of several hundred values | Once compiled, a deep recursion of such a function could end the process without a message: one call used more than a page of the native stack, and Windows lets the stack grow by one page at a time | The pages of a large frame are touched in order. The recursion runs, and continues in the interpreter before the native stack ends. Calls of ordinary functions cost the same as before | MYT-745 |
| Functions and loops of more than 10,000 instructions (about 200 `if` statements on objects, or 600 on numbers) | The JIT compiled them. Time and memory grew with the square of the size: 1,400 `if` statements took 2.1 GB | They run in the interpreter. A loop of its own in such a function is still compiled | MYT-745 |
| Functions that would need more than 32 KB of native stack for one call | Compiled | They run in the interpreter | MYT-745 |
| Objects that compiled code no longer uses | An object given to a call, or returned by one, could stay in memory until a later call of the same compiled code or its end; the local variables of a compiled loop stayed until the next compiled loop ended | They are released when the call returns and when the loop ends, as in the interpreter | MYT-745 |
| `--jit-stats` | A refused function was counted without a reason, and a loop refused for its frame showed the reason of another kind | "Function bailout reasons" lists them; new are `TOO_MANY_INSTRUCTIONS`, `FRAME_TOO_LARGE` and `FRAME_ESCAPE` | MYT-745 |

Nothing to do when upgrading.

Tests: frames of every size and the check that code stays in its frame, a library that is replaced while compiled code uses it, fields that a newer library hides, hash map keys of every kind, refused `Field.set` calls and lambda calls in hot loops, functions and loops too long to compile, objects released after a call (names start with "MYT-745"). The test runner fails a test in which compiled code would have left its frame.

## Unreleased — an object of an unloaded library no longer runs the code of the next version (MYT-745)

| Area | Before | Now | Story |
|---|---|---|---|
| A method call on an object whose library was unloaded (behaviour change) | After another version of the library was loaded, the object ran the methods of that version, on fields it did not have been made for. Without one, the program ended with "has no bytecode", which no `catch` sees; the object's own `toString`, `equals` and `hashCode` were silently replaced by those of `Object` | `IllegalStateException`: "Cannot call Cell::tag: library 'CellLib', which declared class 'Cell', is no longer loaded". The same when the runtime makes the call (text, `HashMap`, `for`-each, `Method.invoke`) and when C++ code does | MYT-745 |
| `getClass()` on such an object (behaviour change) | A `Class` that was not the one `Class.forName` gives, and whose methods ran the new version's code | `IllegalStateException` | MYT-745 |
| A lambda an unloaded library made | An error the script could not catch | `IllegalStateException` with the same text | MYT-745 |
| Fields and types of such an object | A field of a superclass was not found, and the object was no longer of the interfaces of its class | Fields can be read and written, `isClassOf`, casts and `catch` go by the names of the types | MYT-745 |
| `Method.invoke`, `Field.get` with an object of the old version | "Receiver of type Cell is not an instance of Cell" | The message adds why | MYT-745 |
| Objects C++ code keeps across `resetForRebuild` (behaviour change) | Ran the new program's methods | `IllegalStateException`: "... the program that declared class 'Cell' was replaced" | MYT-745 |

Upgrading: a program that reloads a library and goes on using objects made before has to make new ones. Read the fields of the old object and pass them to the new version's constructor. `Int`, `Float`, `Bool` and `String` objects need nothing, nor do collections that the program imports itself.

Tests: 7 new ones in both tiers (LibraryTestSuite_OldObjects.cpp): 28 uses of old objects, each once, often enough to be compiled and in a loop that runs while the library is replaced; reflection, collections and boxes, calls from C++, a rebuild.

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

Migration: see [Reflection migration](#reflection-migration-myt-543-to-myt-558).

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

Migration (MYT-547): see [Reflection migration](#reflection-migration-myt-543-to-myt-558).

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

Migration (MYT-546): see [Reflection migration](#reflection-migration-myt-543-to-myt-558).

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
