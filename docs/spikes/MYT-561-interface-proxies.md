# MYT-561 spike: interface proxies (compile-time synthesis vs runtime redirect)

Branch `MYT-559-561`, 2026-12-18. The question: what is the cheapest sound way to make an object
that implements an interface and passes every call to a handler, as Java's
`java.lang.reflect.Proxy` and C#'s `DispatchProxy` do? This is what mocking, interception and
remoting frameworks are built on.

**Decision: compile-time synthesis.** A prototype is in the tree as an experimental feature:
- `@Proxyable` on an interface makes the optimizer's `ProxySynthesisPass` generate the class
  `$Proxy$<I>`.
- `lib/reflect/Proxy.mt` provides `InvocationHandler` and `Proxy::newProxyInstance`.

The generated class is ordinary bytecode, so the interpreter, the inline caches, the JIT and
`.mtc` / `.mtcLib` output need no change (`vm/` is untouched). A runtime redirect would have
to change about eight call paths in the interpreter and the JIT. It would send every proxied call
down the slow path, and both earlier runtime fallbacks of this kind shipped tier divergences.

## Deliverable 1: the prototype

**What the pass generates.** For `@Proxyable interface Greeter { function greet(string name):
string; function reset(): void; }`, `ProxySynthesisPass` generates:

```
class $Proxy$Greeter implements Greeter {
    private final InvocationHandler h;
    private final Method[] methods;
    public constructor(InvocationHandler h) {
        this.h = h;
        this.methods = Proxy::_methodsOf(["Greeter", "Greeter"], ["greet", "reset"], [1, 0]);
    }
    public function greet(string name): string {
        return (string) Proxy::_checkReturn(this.h.invoke(this, this.methods[0], [name]), "Greeter.greet");
    }
    public function reset(): void {
        this.h.invoke(this, this.methods[1], []);
    }
}
```

- A nullable return type (`Greeter?`) skips `_checkReturn`. For any other return type,
  `_checkReturn` turns a `null` result into a `NullPointerException` that names the method. A
  bare cast would do something different per type: `(int) null` throws "Cannot cast null to int",
  and so does `(string) null` (it gave the string `"null"` when this was written), while
  `(Foo) null` gives `null` even into a non-nullable `Foo`.
- An argument goes into the `Object[]` literal as it was passed: a raw `int` or `string`, a
  value object (copied). The handler's result is cast back the same way a compiled cast does it
  (`(int)` unboxes an `Int`, MYT-611).
- Each method's `Method` is looked up once per proxy, on the interface that declares it, by name
  and parameter count. It is the same canonical mirror `Class.getMethod` returns (MYT-543).

**Where the code is:**
- `mType/optimizer/passes/ProxySynthesisPass.*`, `passes/proxy/ProxyPolicy.*` (which
  interfaces, which methods), `passes/proxy/ProxyCodegen.*` (the class), and
  `passes/proxy/ProxyAstBuilders.hpp`.
- `OptimizationConfig::enableProxySynthesis` is on wherever Lombok is.
- The pass runs after `StructuralEqualitySynthesis`, which leaves the proxy class alone because
  its fields are not all `int`.
- The names it writes are in `constants/StdlibContract.hpp` (`stdlib::reflect`). The stdlib
  contract test checks them against `lib/reflect/Proxy.mt`.
- The marker is in `validation/builtins/BuiltInAnnotations.cpp`.

**Tests:** `ReflectionTestSuite_Proxies.cpp`, both tiers:
- forwarding of every return kind, and the handler's `Method` is the same mirror as
  `getMethod`;
- the generated class against a hand-written twin of the same shape;
- delegation through `Method.invoke`, with `InvocationTargetException`;
- a value-class argument and result;
- methods inherited through `extends`;
- a 20,000-iteration parity loop, also run as `.mtc`: a site that only sees a proxy, a site warmed
  on a real class and then given a proxy, alternating receivers, string concatenation,
  `Method.invoke` on a proxy, and a handler that throws every 1000th call;
- hidden from discovery;
- six error cases.

**The rules of version 1** (`ProxyPolicy`, documented in `Proxy.mt` and `reflect.md`):
- the interface is declared in the script being compiled, because a pass only sees that file's
  top-level statements;
- it is not generic and has no async or generic methods;
- it extends only interfaces declared in the same script;
- it has at least one method, and no two of its methods have one name and parameter count.

An interface outside these rules gets no class, and `Proxy::newProxyInstance` throws
`IllegalArgumentException` naming the rules. A pass cannot raise a compile error:
`OptimizationPassManager::runPasses` catches and records whatever a pass throws.
`toString`, `equals` and `hashCode` are not forwarded.

## Deliverable 2: what a runtime redirect would need

A runtime redirect would be a class, made at run time, whose methods have no bytecode and are
answered by a per-class native handler. It would need the following, each with a test in both
tiers:

| # | Site | What it would need |
|---|---|---|
| 1 | `ObjectExecutor::invokeInstanceMethod` (`ObjectExecutor_MethodsDispatch.cpp:128-143`) | A branch to the class's handler next to the Object-method fallback, before "has no bytecode". |
| 2 | Method inline cache (`InlineCacheExecutor::tryICDispatch` :203, `slowMethodLookup` :278) | A method with no bytecode gets no cache entry, so every proxied call takes the slow lookup, at every call site. |
| 3 | Cached and polymorphic opcodes (`InlineCacheExecutor_MethodCached.cpp`, `_PolyIC.cpp`) | Their class guard must miss for a proxy and deoptimize; needs a test per opcode. |
| 4 | `jit_call_method` (`JitHelpers_ObjectCalls.cpp:53`) → `VirtualMachine::callMethodFromJit` | The hook beside `tryNativeObjectMethod` (`VirtualMachineJitInterop.cpp:103`), before `throwMethodNotRunnable`. |
| 5 | `jit_call_method_ic` (`JitHelpers_ObjectCallIC.cpp:166`) | A miss falls back to #4; the same no-entry rule as #2. |
| 6 | JIT inlining class guards and OSR (`JitCompiler_ObjectCallMethodInline.cpp`, `JitCompiler_ObjectCallMethod.cpp`) | A guard miss must reach #5. Inlining never applies, because there is no body to inline. |
| 7 | Reflection and host calls: `bodyOf` (`VirtualMachineCallTargets.cpp:101`), `runResolvedMethod` (`VirtualMachineInteropResolved.cpp`), `VirtualMachine::invokeMethod` (`VirtualMachineInteropCall.cpp:42`) | A new `ResolvedCallTarget::Kind` next to `NativeObjectMethod`, including async results. |
| 8 | Native callers that call a script method: `toString` for string concatenation, for-each `iterator()`, the specialized collections' `equals` / `hashCode` | Each audited. |

On top of these, the class itself would need method definitions with no body, interface
conformance, and registry lifetime: removal on rebuild and unload (MYT-540, MYT-556).
The precedent the ticket names, `AnnotationInstanceFactory` (MYT-554), builds classes with fields only: nothing to dispatch.

**Risk:** both earlier per-site fallbacks of this kind shipped tier divergences:
- the JIT threw "has no bytecode" for Object methods the interpreter answered natively (MYT-570);
- store-backed collections ran the `.mt` method body when called through reflection or the host.

**Parity test sketch:** `proxyHotLoop.mt` is the shape such a test would take. Every suite
already runs with and without the JIT; OSR starts at 500 loop iterations
(`LoopProfiler.hpp`), so the 20,000-iteration loops cover the interpreter, the inline caches, the
JIT and OSR. A runtime redirect would add one site per IC opcode, warmed to each cache state
(mono, poly, mega) before the proxy arrives.

## Deliverable 3: verdict

| Topic | Compile-time synthesis (chosen) | Runtime redirect |
|---|---|---|
| Async methods | A forwarding method can be `async` and return the handler's result, which is a `Promise`. Awaiting a Promise that comes back through `Method.invoke` is broken until MYT-647. Version 1 leaves async interfaces out; a follow-up once MYT-647 lands. | Would need Promises built in C++, plus the `isAsync` and `stopOnAwait` handling of the interop shell. Harder. |
| Generic interfaces | The pass sees the type parameters, so it can emit `$Proxy$Repo<T> implements Repo<T>` with `(T)` casts that the runtime checks against the instance's type arguments. Version 1 leaves them out, as the other synthesis passes leave generic classes out. A follow-up. | The handler gets erased values; checking `T` would mean re-implementing the type-parameter cast in C++. |
| Value-class arguments | Works today, pinned by `proxyValueClassArg.mt`: the value goes into the `Object[]` as a copy and casts back intact; escape analysis treats storing it into the array as an escape. No new code. | C++ would have to move stack-allocated arguments to the heap itself. |
| Exported builds | The proxy is an ordinary class in the `.mtc` class metadata (pinned by the `.mtc` round-trip tests). The bytecode format (v19) is unchanged; `.mtcLib` and exe builds carry it the same way. | Nothing to serialize, but every launcher needs the native factory, and a per-class flag in the format would mean format v20. |

## Deliverable 4: non-goal

General runtime code generation (`Reflection.Emit`-style) is out of scope:
- Inline caches and JIT inline guards key on `ClassDefinition*` and cache bytecode targets.
- Field access relies on per-class field index maps fixed at registration.
- Escape analysis decides stack allocation from constructor bodies at compile time.

All of these assume a class's shape is fixed once compiling ends. Proxies are therefore
synthesized at compile time and emitted as ordinary bytecode classes.

## Follow-up story (MYT-660)

**Title:** Interface proxies beyond version 1: imported and generic interfaces, compile errors

**User story:** As a library author, I want `@Proxyable` to work for interfaces I import and for
generic interfaces, and to get a compile error when it cannot apply, so that mocking and
interception frameworks can live in a library.

**Acceptance criteria:**
1. **Imported interfaces.** A `@Proxyable` interface declared in an imported file, or in a
   `.mtcLib` built from source, gets its proxy class. Generate it once, in the module that
   declares the interface, and do not generate it again in each importer.
2. **Generic interfaces.** A generic interface gets a generic proxy class
   (`$Proxy$Repo<T> implements Repo<T>`). `Proxy::newProxyInstance(Class::forName("Repo<Int>"),
   h)` builds the closed form (MYT-551), and its casts check `T`.
3. **Compile errors.** `@Proxyable` on a class, on an interface with an async method (until
   MYT-647), or on an interface whose methods clash by name and parameter count is a compile error
   from `AnnotationValidator`, not a run-time `IllegalArgumentException`.
4. **Missing import.** A script that uses `@Proxyable` without importing `lib/reflect/Proxy.mt`
   gets an error that names the missing import, not "unknown type InvocationHandler" in a class it
   never wrote.
5. **Object methods.** `toString`, `equals` and `hashCode` on a proxy go to the handler, as in
   Java.
6. **Tests.** Every case has fixtures in both tiers and through `.mtc` and `.mtcLib`; no change
   under `vm/`.

**Size:** M. **Blocked by:** MYT-647 (async only). **Relates to:** MYT-561, MYT-551.
