---
title: Async / Await
sidebar_position: 9
---

# Async / Await

An `async` function can wait without stopping the program. It gives its caller a `Promise<T>`, the caller goes on, and the event loop of the VM runs the function on once it can. Everything runs on one thread.

The samples of this page are test fixtures (`mType/tests/testFiles/docExamples/async/`). The text blocks show their output.

## `async` Functions

Write `async` after `function` and declare the result as a `Promise`. In the function you return the value itself; the caller gets a promise of it.

```mtype fixture=async/promisesAreValues.mt
import * from "lib/primitives/Int.mt";

function async one(): Promise<Int> {
    return new Int(1);                       // async wraps the value
}

function same(): Promise<Int> {
    return one();                            // not async: hands on the promise itself
    // return new Int(1);                    // compile error: nothing wraps it here
}

Promise<Int> p = same();
Int n = await p;
print(n.getValue());

Object o = p;
print(o isClassOf Promise);
print(o);
print(p == (Promise<Int>) o);
```

```text
1
true
[Promise:fulfilled]
true
```

Only `async` wraps. A function without it hands on a promise as it is, and no assignment, argument or field turns a value into a promise.

An `async` function that returns `Promise<void>` ends at its last line or with a bare `return;`. [Lambdas](lambdas.md#results) follow the same rules: `async id -> await load(id)`.

## `await`

`await p` gives the value of the promise `p`, or throws the exception it was rejected with. It is allowed in

- `async` functions, methods and lambdas,
- the top level of a script, also in its loops and blocks.

Everywhere else it is a compile error (MT-E0008), because that code has no promise to give to its caller:

| `await` in | Write |
|---|---|
| a function or method that is not `async` | `function async` and a `Promise` as the result, or [`blockOn(promise)`](#blockon) |
| a lambda that is not `async` | `async` in front of the lambda, or `blockOn(promise)` |
| a constructor, also in the arguments of `super(...)` | `await` before you create the object, or `blockOn(promise)` |
| the initializer of a field | `blockOn(promise)` |

```text
error[MT-E0008]: 'await' can only be used inside async functions or at the top level: this function is not async. Write 'function async', or wait with blockOn(promise)
```

A lambda is code of its own: `await` in a lambda that is not `async` is an error in an `async` function too.

`await` takes a promise. A number, a text or an object of another class is a compile error. An `Object` or a `T` may hold a promise, so that is checked when the line runs.

## What Runs When

A call of an `async` function runs at once, up to its first wait. Then the caller goes on with the promise:

```mtype fixture=async/startsAtOnce.mt
import * from "lib/primitives/String.mt";

function async load(string name): Promise<String> {
    print("start " + name);
    await delay(20);
    print("end " + name);
    return new String(name);
}

print("before");
Promise<String> a = load("a");      // runs up to its await, then gives a promise
print("after");
print("got " + (await a).getValue());
```

```text
before
start a
after
end a
got a
```

Only the function that awaits is put aside. Its caller goes on, whether it is `async` or not. So two calls can wait at the same time. Start both, then await them:

```mtype fixture=async/overlap.mt
import * from "lib/primitives/String.mt";

function async load(string name, int ms): Promise<String> {
    await delay(ms);
    print("end " + name);
    return new String(name);
}

// One after the other: 60 ms
String first = await load("a", 40);
String second = await load("b", 20);
print(first.getValue() + second.getValue());

// At the same time: 40 ms
Promise<String> c = load("c", 40);
Promise<String> d = load("d", 20);
print((await c).getValue() + (await d).getValue());
```

```text
end a
end b
ab
end d
end c
cd
```

An `await` of a promise that is settled already does not wait, and nothing else runs in between. `await delay(0)` is the way to let everything else that is ready run once:

```mtype fixture=async/settledGoesOn.mt
import * from "lib/primitives/Int.mt";

function async five(): Promise<Int> {
    return new Int(5);
}

function async work(): Promise<void> {
    print("1");
    Int n = await five();       // settled already: no wait
    print("2, n is " + n.getValue());
    await delay(0);             // lets everything else run first
    print("4");
}

Promise<void> done = work();
print("3");
await done;
```

```text
1
2, n is 5
3
4
```

A function that waits goes on after the code that is running now has finished, never in the middle of it. Several go on in the order in which their promises were settled. Those that wait for the same promise go on in the order in which they began to wait:

```mtype fixture=async/jobOrder.mt
import * from "lib/primitives/Int.mt";

function async tick(): Promise<void> {
    await delay(5);
}

function async waiter(string name, Promise<void> signal): Promise<void> {
    await signal;
    print(name + " goes on");
}

Promise<void> signal = tick();
waiter("a", signal);
Promise<void> b = waiter("b", signal);
print("both wait");
await b;
print("top level goes on");
```

```text
both wait
a goes on
b goes on
top level goes on
```

### Shared State

Between two waits nothing interrupts a function, so it needs no locks. During a wait other functions run and may change what it has looked at. Check again after the `await`:

```mtype fixture=async/sharedState.mt
class Stock {
    public int left = 1;

    public constructor() { }

    public function async buy(string who): Promise<void> {
        if (this.left > 0) {
            await delay(5);             // others run here
            this.left = this.left - 1;
            print(who + " buys, left: " + this.left);
        }
    }
}

Stock stock = new Stock();
Promise<void> a = stock.buy("ann");
Promise<void> b = stock.buy("bob");
await a;
await b;
```

```text
ann buys, left: 0
bob buys, left: -1
```

Both calls saw `left` at 1. Taking the item before the wait would be right here.

### Value Objects

A method of a [value class](classes.md#value-classes) works on a copy of the object, and the caller gets that copy back when the call returns. An `async` method returns at its first wait. What it changes before that wait reaches the caller. A later change would be lost, so it is a compile error: an assignment to a field of `this`, `++` and `--`, and a call of a method that changes `this`, after an `await` or in a loop that has one. Return a new value instead:

```mtype fixture=async/valueObjects.mt
value class Counter {
    public int n;

    public constructor(int n) {
        this.n = n;
    }

    public function async next(): Promise<Counter> {
        this.n++;                           // before the first wait: the caller gets it
        await delay(5);
        // this.n++;                        // compile error: the change would be lost
        return new Counter(this.n + 1);     // a later result is returned
    }
}

Counter counter = new Counter(1);
Promise<Counter> later = counter.next();
print(counter.n);
counter = await later;
print(counter.n);
```

```text
2
3
```

A lambda in a method of a value class shares `this` with the method. When it runs after the method has returned, or after the method's first wait, it changes an object that the caller no longer gets. The compiler cannot tell when a lambda runs, so it does not find every such change:

```mtype fixture=async/valueLambda.mt
interface Task {
    function async run(): Promise<void>;
}

value class Counter {
    public int n = 0;

    public constructor() { }

    public function addLater(): Promise<void> {
        Task task = async () -> {
            await delay(5);
            this.n++;                       // runs after the method has returned
            print("in the lambda: " + this.n);
        };
        return task.run();
    }
}

Counter counter = new Counter();
await counter.addLater();
print("in the variable: " + counter.n);
```

```text
in the lambda: 1
in the variable: 0
```

A lambda that is not `async` does the same when it is called that late. Use an ordinary class when a later change has to be seen.

## Errors

An exception that leaves an `async` function rejects its promise. The `await` throws it, so `try`, `catch` and `finally` work as around a plain call:

```mtype fixture=async/rejection.mt
import * from "lib/primitives/Int.mt";
import * from "lib/exceptions/RuntimeException.mt";

function async price(int id): Promise<Int> {
    await delay(5);
    if (id < 0) {
        throw new RuntimeException("no such product: " + id);
    }
    return new Int(id * 10);
}

try {
    int total = await price(3) + await price(-1);
    print(total);
} catch (RuntimeException e) {
    print("failed: " + e.getMessage());
} finally {
    print("done");
}
```

```text
failed: no such product: -1
done
```

An error that no `catch` can take in plain code, such as a division by zero, ends the `async` function without running its `catch` or `finally`. The code that awaits it gets a `RuntimeException`, which it can catch ([Exceptions](../stdlib/exceptions.md#errors-of-the-run-time)).

### Unhandled Rejections

A rejection that nobody awaits ends the program, as an uncaught exception does: with its report and exit code 1. Here line 12 of a script calls `save(-1);` and drops the promise:

```text
error[MT-E5003]: uncaught exception of type 'RuntimeException': no such order: -1
  --> orders.mt:6:9
   |
 6 |         throw new RuntimeException("no such order: " + id);
   |         ^ thrown here
   = stack trace:
         at save/int (orders.mt:12:9)
         nothing awaited the promise this rejected
```

This is checked each time all code that is ready has run. Awaiting the promise later than that is too late. It matters when you start several calls and await them one after the other: the second may fail while you still wait for the first. Let such a function catch its own errors:

```mtype fixture=async/twoRejections.mt
import * from "lib/exceptions/RuntimeException.mt";

function async load(string name, int ms): Promise<void> {
    await delay(ms);
    throw new RuntimeException("cannot load " + name);
}

// Catches its own error, so nothing is left unhandled.
function async tryLoad(string name, int ms): Promise<void> {
    try {
        await load(name, ms);
    } catch (RuntimeException e) {
        print(e.getMessage());
    }
}

Promise<void> a = tryLoad("a", 20);
Promise<void> b = tryLoad("b", 5);          // fails while the script still waits for a
await a;
await b;
print("done");
```

```text
cannot load b
cannot load a
done
```

An application that embeds mType can take these rejections itself ([Native Interop](../cli/native-interop.md#async-calls)).

## When a Program Ends

After the last line of the script the program goes on while there is work: functions that can go on, timers, network operations, and a server that listens. There is no limit of time. Call `stop()` on a server to let the program end.

```mtype fixture=async/programEnd.mt
function async heartbeat(): Promise<void> {
    for (int i = 1; i <= 3; i++) {
        await delay(10);
        print("beat " + i);
    }
}

heartbeat();                          // nobody awaits it
print("last line of the script");
```

```text
last line of the script
beat 1
beat 2
beat 3
```

A call that still waits when no work is left can never go on. That is an error with exit code 1, and no `catch` or `finally` runs. It happens when two calls wait for each other. The report names each call that waits (the first 20):

```text
error[MT-E5005]: await would never end: nothing is left to run that could settle the promise
  --> turns.mt:9:13
   |
 9 |             await next;
   |             ^
   = stack trace:
         Turn::run waits at turns.mt:9:13
         Turn::run waits at turns.mt:9:13
         the script waits at turns.mt:19:1
```

An exception that leaves the top level of the script ends the program at once. Calls that still wait do not go on.

## `blockOn`

`blockOn(promise)` waits in code that cannot be `async`, such as a constructor or a method of an interface you did not write. It is built in and needs no import. It has the type that `await` has, and throws the rejection as `await` does.

```mtype fixture=async/blockOn.mt
import * from "lib/primitives/Int.mt";

function async load(int id): Promise<Int> {
    await delay(10);
    return new Int(id * 10);
}

class Cache {
    public int value;

    public constructor(int id) {
        this.value = blockOn(load(id));     // a constructor cannot be async
    }
}

function total(int a, int b): int {
    return blockOn(load(a)) + blockOn(load(b));
}

print(new Cache(4).value);
print(total(1, 2));
```

```text
40
30
```

`blockOn` holds up its caller, and the caller's caller. Everything else goes on, so **other functions run in the middle of yours**. Look again at shared state after it, as after an `await`.

Use `await` wherever you can:

- Waits with `blockOn` end in the reverse order of their start. If another function calls `blockOn` while yours waits, your wait ends only after that one, even when your promise is settled.
- A wait uses the native stack. Very many inside each other end in a stack overflow.
- When nothing is left to run that could settle the promise, `blockOn` throws an `IllegalStateException`, which `catch` can take.
- An application that embeds mType can forbid it. Then a `blockOn` of a pending promise throws an `IllegalStateException`. An application that calls scripts once per frame should do so: the frame would stand still.

An `Object` has to be cast first: `blockOn((Promise<Int>) o)`.

## Timers

| Function | Gives |
|---|---|
| `delay(int ms)` | a `Promise<void>` that is settled after `ms` milliseconds |
| `delayReject(int ms, Exception exception)` | a `Promise<void>` that is rejected with that exception after `ms` milliseconds |

Both are built in. Timers run in the order of their time, and two for the same time in the order in which they were made. A time below 0 counts as 0.

`await delay(0)` gives way once: everything that is ready runs, then the function goes on.

## A Complete Example

```mtype fixture=async/asyncMain.mt
class Message {
    private string text;

    public constructor(string text) {
        this.text = text;
    }

    public function getText(): string {
        return this.text;
    }
}

function async getMessage(): Promise<Message> {
    return new Message("Hello from async");
}

function async main(): Promise<Message> {
    Message msg = await getMessage();
    print("Result: " + msg.getText());
    return msg;
}

main();
```

```text
Result: Hello from async
```

In a [native executable](../cli/projects.md#the-main-of-an-executable) the `main` of the `@EntryPoint` class may be `async` too.

## A Promise Is an Object

A `Promise<T>` converts to `Object` like every other reference: it can be an `Object` argument, an element of a collection, an operand of `isClassOf` and a cast, and it answers `toString()`, `equals()`, `hashCode()` and `getClass()`. Two promises are equal when they are the same promise. It is no other class: casting it to one throws.

This means a forgotten `await` compiles where an `Object` is expected: `print(getMessage())` and `"" + getMessage()` show `[Promise:fulfilled]`, `[Promise:pending]` or `[Promise:rejected]`, not the message. A parameter, variable or return of the result's own type still reports it: `cannot assign Promise<Message> to Message`.

## Coming from Node.js

| Node.js | mType |
|---|---|
| `await` always lets other jobs run first | An `await` of a settled promise goes on at once. `await delay(0)` lets other work run |
| An `async` function can return anything | The result is declared as `Promise<T>`, and a missing `await` is a compile error where the types differ |
| `await` is allowed in `async` functions and at the top level of a module | The same, at the top level of every script |
| `setTimeout(f, ms)` | An `async` function that begins with `await delay(ms)` |
| `.then(...)`, `Promise.all`, `new Promise(...)` | Not there yet. Start the calls, then `await` one after the other |
| No way to wait in code that is not `async` | `blockOn(promise)` |
| An unhandled rejection ends the program with exit code 1 | The same |
| An endless `await` at the top level ends with exit code 13, in a function without a word | An error that names every call that waits, exit code 1 |
| Promise jobs run before timers | The same |

## Upgrading from Earlier Versions

- **A call you do not await no longer stops its caller.** Often the caller went on only when the call had finished. Now it goes on at the first wait of the call. Code that needs the call to be finished has to `await` it.
- Two calls can overlap now. Look at shared state again after each `await`.
- `await` in a function, method, constructor, field initializer or lambda that is not `async` is an error. Make it `async`, or use `blockOn(promise)`. Compile `.mtc`, `.mtcLib` and executables that have one again; they are refused when they are loaded.
- A program used to end after 10 seconds or 10,000 steps on the event loop, without a word. Now it ends when nothing is left to do. A server that listens needs its `stop()`.
- A rejection that nobody handles, and a call that can never go on, end the program with exit code 1. Both were silent.

## See Also

- [Standard Library / Network](../stdlib/net.md) — async HTTP and TCP examples.
- [`mtest` Async Tests](../stdlib/mtest.md#async-tests) — testing `async` code.
- [Native Interop](../cli/native-interop.md#async-calls) — calling `async` methods from C++.
