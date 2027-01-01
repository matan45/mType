---
title: Native Interop (FFN)
sidebar_position: 6
---

# Native Interop — Foreign Function Native (FFN)

mType exposes three bridges to/from C++:

| Direction | Mechanism | Used for |
|---|---|---|
| **mType → C++ (built-in)** | Native functions registered with `NativeRegistry` | Built-in I/O, math, networking, JSON; the standard library is built on this. |
| **mType → C++ (runtime plugin)** | `__plugin_load("./mything.dll")` loads a shared library that registers natives via a stable C ABI | Third-party bindings (graphics, ML, hardware) shipped without rebuilding the interpreter. |
| **C++ → mType** | `@Script` annotation + `ScriptAPI` from the embedding host | Game engines, plugins, or any C++ host that wants to drive mType objects. |

## Calling C++ from mType

The standard library is wired this way: `print`, `sqrt`, `sin/cos/tan`, `strLength`, `parsePrimitive`, `hashCode`, the JSON module, and the networking module are all C++ functions exposed as ordinary mType callables.

### C++ side — register a native

`NativeRegistry::registerNativeFunction(name, fn)` adds a function to the runtime. The `NativeBinder::bind` helper auto-converts ordinary C++ signatures (`double sqrt_fn(double x)`, `int64_t strLength_fn(const std::string&)`, etc.) into the engine's `Value` calling convention.

```cpp
// mType/environment/registry/builtin/BuiltinNatives.cpp
static double sqrt_fn(double x) { return std::sqrt(x); }
static int64_t strLength_fn(const std::string& s) {
    return static_cast<int64_t>(s.length());
}

void registerBuiltins(NativeRegistry& registry) {
    registry.registerNativeFunction("sqrt",      NativeBinder::bind("sqrt",      &sqrt_fn));
    registry.registerNativeFunction("strLength", NativeBinder::bind("strLength", &strLength_fn));
}
```

List a native that scripts call by name in `mType/environment/registry/builtin/BuiltinSignatures.hpp` with its parameters and return type. The compiler types a call from that table, so `strLength(s) + 1.5` converts the `int` to a `float` and `string t = strLength(s)` is a compile error, and the language server shows the same signature. The result of a native that is not listed, such as one of a plugin or of your host program, has no type until it runs: assign it to a typed variable or cast it before you mix number types. Only the cast checks it: `int n = (int) __native__h_count()` fails when the native returns a text, `int n = __native__h_count()` keeps the text. The JIT compiles a function that calls such a native like any other.

For functions that need direct access to the runtime (e.g. to allocate objects or schedule async work), pass a `NativeFunction` taking `(NativeContext, args)` directly:

```cpp
registry->registerNativeFunction(
    "__json_serialize",
    { /*userData=*/nullptr, /*thunk=*/__json_serialize });
```

### mType side — call the native

Native functions are called like any other mType function. The standard library wraps low-level natives in higher-level classes (e.g. `Json`, `Http`, `Random`) so user code never sees the underscore-prefixed names directly. If you're adding a new native binding, the stdlib convention is to give it a `__name` C++ identifier and wrap it from a regular `.mt` class:

```mtype
// lib/math/Random.mt (sketch)
public class Random {
    public function nextInt(int min, int max): int {
        return __random_nextInt(min, max);   // resolves to the C++ binding
    }
}
```

The standard library's source is in [matan45/mTypeLib](https://github.com/matan45/mTypeLib); the C++ side lives under `mType/environment/registry/builtin/`, `mType/json/`, `mType/net/`, and `mType/reflection/`.

## Runtime Native Plugins (`.dll` / `.so` / `.dylib`)

Built-in natives ship inside `mType.exe`. **Plugins** are native shared libraries loaded at runtime by an `.mt` script — third parties can package and distribute "mType-bindings-for-X" without rebuilding the interpreter.

The runtime exposes two natives:

| Function | Purpose |
|---|---|
| `__plugin_load(path: string): void` | Opens a `.dll`/`.so`/`.dylib`, calls its `mtype_plugin_register`, registers any natives it declares. Throws a `RuntimeException` on a missing file, architecture mismatch, missing entry point, or ABI version mismatch. |
| `__plugin_unload(path: string): void` | Removes the plugin's registered natives, invalidates inline-cache slots holding plugin function pointers, then closes the OS handle. A later call of one of them throws an `IllegalStateException` ("Function not found: ..."). |

### Plugin author quick start

A plugin is a single shared library that includes one C header (`mType/plugin/PluginHostApi.h`). It does **not** link against the engine — only the C ABI is shared, so a plugin built with one toolchain (MSVC vNNN, gcc, clang) loads cleanly into an engine built with another.

> **Naming convention**: plugin natives **must** be registered under names starting with `__native__`. The mType compiler validates every called function against the registry at compile time and rejects unknown names — but plugin natives are registered at runtime by `__plugin_load`, after compilation. The `__native__` prefix is the explicit opt-out: any name with this prefix is treated as runtime-resolved and skipped from compile-time existence checks. Built-in natives keep the regular `__name` convention (`__json_serialize`, `__plugin_load`, …) and remain compile-time validated. Pick `__native__yourmod_op` to match.


Minimal plugin (`hello.cpp`):

```cpp
#include "PluginHostApi.h"
#include <string>

static const MTypePluginHost* g_host = nullptr;

static MTypeValue* greet(void*, MTypeContext* ctx,
                         const MTypeValue* const* args, int argc) {
    if (argc != 1 || g_host->getTag(args[0]) != MT_TAG_STRING) {
        g_host->raiseError(ctx, "PluginError", "expected one string arg");
        return g_host->makeNull(ctx);
    }
    size_t n = 0;
    const char* name = g_host->getString(args[0], &n);
    std::string out = "hello, "; out.append(name, n);
    return g_host->makeString(ctx, out.c_str(), out.size());
}

extern "C" MTYPE_PLUGIN_EXPORT
int mtype_plugin_register(uint32_t hostAbiVersion,
                          const MTypePluginHost* host,
                          MTypeContext* registrationCtx) {
    if (hostAbiVersion != MTYPE_PLUGIN_ABI_VERSION) return 1;
    g_host = host;
    host->registerFunction(registrationCtx, "__native__hello_greet", &greet, nullptr);
    return 0;
}
```

Build it as a shared library that exports `mtype_plugin_register`. From `.mt` code:

```mtype
__plugin_load("./hello.dll");
print(__native__hello_greet("world"));   // -> "hello, world"
__plugin_unload("./hello.dll");
```

A complete buildable example with a CMake project lives at [`examples/plugin-hello/`](https://github.com/matan45/mType/tree/dev/examples/plugin-hello).

### The host C ABI

The `MTypePluginHost` struct is a function-pointer table (no C++ types cross the DLL boundary). The plugin uses it for every interaction with the engine:

| Group | Members |
|---|---|
| **Constructors** | `makeNull`, `makeVoid`, `makeBool`, `makeInt`, `makeFloat`, `makeString`, `makeArray(elemTag, length)`, `makeObject(className)` |
| **Inspection** | `getTag`, `getBool`, `getInt`, `getFloat`, `getString` |
| **Arrays (read+write)** | `arrayLen`, `arrayGet`, `arraySet` (mType arrays are fixed-size — choose `length` at `makeArray`) |
| **Objects (read+write)** | `objGet(obj, fieldName)`, `objSet(obj, fieldName, v)` — any field of the object, whatever its access level. `objSet` follows the script's rules (MYT-658): the value is widened or boxed for the field's type, and an assigned final field, a value of another type, `null` for a non-nullable field and an unknown field are refused |
| **Registration** | `registerFunction(ctx, name, fn, userData)` — call from `mtype_plugin_register` only |
| **Errors** | `raiseError(ctx, type, message)` — non-throwing; the host trampoline rethrows after the plugin returns |
| **Existence checks** *(ABI v2)* | `hasClass(ctx, name)`, `hasFunction(ctx, name)` — `hasClass` answers as script reflection does: by the class's own name; an import alias in a script is a name of that file only and does not count, nor does a compiler-internal name (`$` or `__` in front, `<` anywhere); `hasFunction` answers 1 exactly for the names `listFunctions` lists (a 1 for a native does not mean `callFunction` can call it: `callFunction` runs compiled mType functions) |
| **Enumeration** *(ABI v2)* | `listClasses(ctx, cb, userData)`, `listFunctions(ctx, cb, userData)` — invoke `cb(userData, name)` once per name. `listClasses` lists the classes `Library.getClasses` lists: one name per class, in byte order, no compiler-internal name. `listFunctions` lists the mType functions and the registered natives in one list, in byte order, no name twice, leaving out compiler- and engine-internal names (`$` or `__` in front, `<` anywhere) except `__native__` ones: name your plugin's natives `__native__...` to keep them visible (MYT-657) |
| **Reentrancy** *(ABI v2)* | `callFunction(ctx, name, args, argc)`, `callMethod(ctx, receiver, name, args, argc)` — call back into mType from a plugin native; runs on the VM thread, saves/restores VM IP and call stack across the inner execution |

### Lifetime, errors, and ABI versioning

- **Value lifetime.** Every `MTypeValue*` handed to a plugin (input args, return values from `makeXxx` / `arrayGet` / `objGet`) is owned by a per-call host arena. Pointers are valid only for the duration of the current native call. To retain a primitive across calls, copy it out with `getInt`/`getFloat`/`getString`/etc.
- **Errors.** Do **not** `throw` C++ exceptions across the DLL boundary. Use `host->raiseError(ctx, type, message)`, then return immediately (`return host->makeNull(ctx);`). The host detects the pending error after your function returns and raises it into the calling `.mt` script as an mType exception: of the class `type` when the program has an exception class of that name (`"IllegalArgumentException"`, or one of its own that extends `Exception`), else a `RuntimeException` with the message `type: message`. The program must import `lib/exceptions/Exception.mt` or a file that does; without an exception class the error ends it. A refused `objSet` (status `MT_ERR_TYPE`) and an `objGet` of an unknown field record such an error themselves (MYT-658), so the script sees it even if the plugin ignores the status; the first such error is kept, and a later `raiseError` replaces it.
- **ABI version.** `mtype_plugin_register`'s first argument is the host's ABI version. Plugins must check it equals `MTYPE_PLUGIN_ABI_VERSION` (defined in the header) and return non-zero on mismatch — the loader will close the library and report failure.

### Reentrancy

Plugin natives can call back into mType via `host->callFunction` / `host->callMethod` (ABI v2). The inner call runs on the same VM thread and saves/restores the VM's IP and call stack — the same machinery `ScriptAPI` uses for C++ → mType embedding. Errors thrown by the inner mType code are surfaced to the original `.mt` caller after the plugin's outer native returns; after a failed call the plugin should return promptly rather than continue.

```cpp
/* Look up an mType function by name, call it twice (f(f(value))) */
if (!host->hasFunction(ctx, funcName)) {
    host->raiseError(ctx, "PluginError", "no such function");
    return host->makeNull(ctx);
}
const MTypeValue* args1[] = { host->makeInt(ctx, value) };
MTypeValue* r1 = host->callFunction(ctx, funcName, args1, 1);
const MTypeValue* args2[] = { r1 };
return host->callFunction(ctx, funcName, args2, 1);
```

The name of a function or method is enough as long as one of that name takes the number of arguments given. When several do, the parameter types follow the name: `"scale/int"`, `"put/Apple"`, `"put/int,string"`. The name alone is then an error that lists the choices ("Method name 'put' is ambiguous: class 'Bag' has 'put/int', 'put/Apple'. Give the parameter types with the name"). A method called this way is the one the object's class has, so an override runs. Private overloads do not count beside one that is not. `hasFunction` knows plain names only: 1 for `"scale"`, 0 for `"scale/int"`.

### Current limitations

- Plugins run on the single VM thread.
- No sandboxing: plugins run with full process privileges.
- No hot-reload, no manifest-based discovery — `__plugin_load` takes a literal absolute or CWD-relative path.

## Calling mType from C++

Mark the class with `@Script`, then drive it from C++ via the `ScriptAPI` facade.

### Mark the mType class

```mtype
@Script
public class GameLogic {
    public constructor() { }

    public function onStart(): void { print("started"); }
    public function onUpdate(float deltaTime): void { /* ... */ }
    public function onDestroy(): void { }

    // Runs up to its first wait when C++ calls it. Then C++ gets the promise.
    public function async onInteropTest(string msg): Promise<void> {
        print("before await: " + msg);
        String result = await someAsyncOp(msg);
        print("after await: " + result);
    }
}
```

The class must not be `abstract`, and it needs what the next section lists. It need not be `public`.

### Lifecycle hooks

The `@Script` validator requires a constructor without parameters and three methods, which the class may inherit:

- `onStart(): void` — called once after construction.
- `onUpdate(float deltaTime): void` — called every frame.
- `onDestroy(): void` — called once before teardown.

A host may additionally invoke these **optional** hooks *by name, only if the class declares them*
(an absent hook is simply skipped — it is never required):

- `onLateUpdate(float deltaTime): void` — a post-update pass that runs **after** the host's per-frame
  physics/navmesh integration and transform sync. `deltaTime` is the same scaled gameplay delta as
  `onUpdate`.
- `onFixedUpdate(float deltaTime): void` — fixed-timestep update.
- `onEnable(): void` / `onDisable(): void` — component enable / disable.

Within a frame the order is `onUpdate` → host physics/navmesh + transform sync → `onLateUpdate`.
**Use `onLateUpdate` for reads that must happen after physics/navmesh movement** — e.g. following a
nav-paced unit's post-move position or velocity — so the value reflects this frame's final position
instead of trailing a frame behind.

### Drive it from C++

The host constructs a `ScriptAPI` over an `Environment` and a `VirtualMachine`, then locates classes, instantiates them, and invokes methods:

```cpp
services::ScriptAPI api(env, vm, program);

// Find an @Script class and instantiate it
value::Value gameObj = api.createObject("GameLogic", /*ctorArgs=*/{});

// Call methods (sync return)
api.callMethod(gameObj, "onStart", {});

// An async method gives a promise: see Async Calls below
value::Value promise = api.callMethod(gameObj, "onInteropTest", {
    value::Value(std::string("from C++"))
});
```

`callFunction(name, args)` runs free functions; `callMethod(obj, name, args)` dispatches on a specific instance; `callStaticMethod(className, name, args)` runs a static method. When a name has several overloads with that many parameters, the parameter types follow it, as for [plugins](#reentrancy): `api.callMethod(bag, "put/Apple", {apple})`. `createObject(className, args)` runs the constructor that fits the arguments; when several fit equally well, as `null` does for a `Point?` and a `Size?`, that is an error that names them, and the parameter types follow the class: `api.createObject("Shape/Point", {value::Value(nullptr)})`.

Read a text that a script returns, or passes to a native, with `value::asStringView(v)`, not with `value::asString(v)`: a script does not keep its texts as `std::string`.

### Async Calls

A call of an `async` function or method runs it at once, up to its first wait. Then C++ gets the promise as a `Value`, settled or pending. What is left goes on when the host runs the event loop, and only then. Everything runs on the thread that runs the loop:

| Call | What it does |
|---|---|
| `vm->ensureEventLoop()` | Gives the loop, and makes it first when there is none yet. `vm->getEventLoop()` does not make one: it may give null. |
| `loop->tick()` | Runs what can run now and never sleeps. True when more can run already. |
| `loop->run(budget)` | Runs until no work is left, and sleeps while it has to wait. The budget, a time and a number of callbacks, may be left out. Gives `Drained`, `Stopped` or `BudgetExceeded`. |
| `loop->runUntil(done)` | The same, until `done()` is true. |
| `loop->hasWork()` | Whether anything is left: functions that can go on, timers, network operations, a server that listens. A call that waits for a promise of the host is no work of the loop. |
| `loop->stop()` | Ends `run` after the callback it is in. Any thread may call it. |
| `loop->post(callback)` | Runs the callback on the thread of the loop. Any thread may call it. |

To wait for one call, run the loop until its promise is settled:

```cpp
value::Value result = api.callMethod(gameObj, "onInteropTest", {
    value::Value(std::string("from C++"))
});

const auto promise = value::asPromise(result);
promise->markHandled();                         // the host looks at the outcome itself
vm->ensureEventLoop()->runUntil([&] { return !promise->isPending(); });
if (promise->isRejected()) std::cerr << promise->getError() << '\n';
```

`getValue()` gives the value of a fulfilled promise.

#### A Host with a Frame Loop

Such a host never waits. It gives scripts a native that returns a promise, settles the promises once per frame, and lets the loop run what can go on:

```cpp
// What scripts wait for: one promise for each call of nextFrame().
using Promises = std::vector<std::shared_ptr<value::PromiseValue>>;

value::Value nextFrame(void* userData, environment::NativeContext&, std::span<const value::Value>)
{
    auto promise = std::make_shared<value::PromiseValue>();
    static_cast<Promises*>(userData)->push_back(promise);
    return value::Value(promise);
}

void runFrame(vm::runtime::VirtualMachine& vm, Promises& waiting)
{
    for (const auto& promise : std::exchange(waiting, {}))
    {
        promise->resolve(std::monostate{});     // runs nothing yet
    }
    auto* loop = vm.ensureEventLoop();
    int turns = 64;                             // leave the rest to the next frame
    while (turns-- > 0 && loop->tick()) { }
}
```

The setup, before the first script runs:

```cpp
registry->registerNativeFunction("__native__game_nextFrame", {&waiting, nextFrame});
vm->setBlockOnEnabled(false);
vm->setRejectionHandler([](const value::PromiseRejection& rejection) {
    std::cerr << "a script failed: " << rejection.message << '\n';
});
```

Scripts can then wait for the next frame in any `async` function:

```mtype
function async nextFrame(): Promise<void> {
    await __native__game_nextFrame();
}

function async openDoor(): Promise<void> {
    for (int step = 1; step <= 3; step++) {
        await nextFrame();
        print("door " + step);
    }
}
```

- **Settling.** `resolve(value)` and `reject("text")` belong to the thread of the VM. Another thread hands its result over with `loop->post(...)`. A promise can be settled once; a second time throws.
- **`blockOn`.** With `setBlockOnEnabled(false)`, a [`blockOn`](../language/async-await.md#blockon) of a pending promise throws an `IllegalStateException` in the script; one of a settled promise still gives its value. Forbid it in every host that calls scripts from its frame loop: the frame would stand still, and a promise that only the next frame settles would never come.
- **Rejections nobody handles.** The function given to `setRejectionHandler` hears of each one, with its `message`, `exceptionTypeName`, `exceptionValue` and `thrownAt`, and the scripts go on. Without one, `tick()` and `run()` write `Unhandled rejection: <message>` to `stderr`. The promise of a call that C++ made counts as well. Call `markHandled()` on it when the host looks at the outcome itself.
- **Whole programs.** `runScript` runs a script and its loop to the end, as the command line does, so the top level of such a script must not wait for a promise that the host settles later: that wait would never end, which is an error. Let the script declare its classes and functions, and call them. `services::runToEnd(*vm)` does the second half alone, for a host that starts a program itself. `vm->setProgramBudget(budget)` limits how long both may take; past it they throw.

## CLI Helpers

Two flags help you inspect and exercise the embedding surface without writing C++ code:

| Flag | Purpose |
|---|---|
| `mType --find-script-classes <file.mt>` | Lists every `@Script` class declared in the file (and its imports). |
| `mType --test-script-objects <file.mt>` | Demo: creates each `@Script` object and calls its `onStart` from C++. |

Use the second one as a smoke test when adding `@Script` classes.

## See Also

- [Annotations — `@Script`](../language/annotations.md)
- [Async / Await](../language/async-await.md) — what runs when, and what ends a program
- [Reflection](../stdlib/reflect.md) — for discovering classes and methods at runtime from inside mType
- [`docs/embedding-inventory.md`](https://github.com/matan45/mType/blob/dev/docs/embedding-inventory.md) — every host-facing reflection function, and whether it goes through the reflection core
- [`ScriptApiNativeTestSuite.cpp`](https://github.com/matan45/mType/blob/dev/mType/tests/suites/ScriptApiNativeTestSuite.cpp) — tests that drive scripts through `ScriptAPI`
