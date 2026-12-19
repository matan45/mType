# MYT-560 spike: method handles (a `Method` as a fast callable)

Branch `MYT-559-561`, 2026-12-18. The question: should mType turn a `Method` into a fast
callable, the way Java has `MethodHandle` and C# has `Delegate.CreateDelegate`? If so,
should it be a library-level pre-bound handle, a VM-level handle (a `Method` converted into a
real lambda value), or neither?

**Decision: neither.** A pre-bound handle saves almost nothing, because what it skips is small.
The real cost is the `.mt` frame of `Method.invoke`'s one-line wrapper. Removing that frame
makes a reflective call about 35% cheaper in both tiers, and with the JIT brings it within 4% of a
lambda call. The follow-up story does that (text below).

## What was measured

| Variant | What it runs | Where |
|---|---|---|
| V1 direct | `t.add(a)` | `benchmarks/reflection_handle_direct_hot.mt` |
| V2 invoke | `m.invoke(t, args)` after exact binding (MYT-550) | `benchmarks/reflection_handle_invoke_hot.mt` |
| V3 bound | a script `BoundMethod` (fields `Method` + receiver, `call(args)` → `invoke`): a pure-`.mt` `Method.bind` | `benchmarks/reflection_handle_bound_hot.mt` |
| V5 lambda | `AddFn fn = a -> { target.add(a); }`, the ceiling a VM-level handle could reach | `benchmarks/reflection_handle_lambda_hot.mt` |
| V4 native | a native pre-bound handle; spike-only patch, never committed (below) | scratch `reflection_handle_native_hot.mt` |
| V2′ | V2 on the patched exe (target held by reference) | scratch |
| V2n | the script calling `__reflect_methodInvoke(m, t, args)` directly, skipping the `.mt` wrapper | scratch |

All variants do 10 rounds × 120,000 calls of `HandleTarget.add(Arg)` (1.2 M calls) and print one
checksum line.

**V4 patch:**
- `__reflect_methodBind(method, receiver)` runs the access check, the plan build and the receiver
  check once.
- `__reflect_methodInvokeBound(handle, receiver, args)` skips `resolveMirror`, the access check
  and the receiver subclass walk. It still converts the arguments, resolves the cached target and
  wraps exceptions. It reaches `ctx.vm->invokeResolved` with the target held by reference.
- A `NativeBoundMethod` class in the patched `Class.mt` calls it.

**Method:**
- Scratch builds, all compiled the same way (`sb.py`).
- Both exes in one `bin\` directory; P-cores pinned.
- `--benchmark` (1 warm-up + 3 measured runs per launch), 5 alternating rounds per tier.
- Median of the run medians. `p` is an exact two-sided permutation test on the 5 + 5 run
  medians; 0.008 is its smallest possible value.
- Every figure includes the startup of compiling the `lib/reflect` import, the same for all
  variants. "Per call" is (T_variant − T_direct) / 1.2 M.
  - **Correction (MYT-562, 2026-12-19):** this line said "about 350 ms". Measured, the import costs
    13–17 ms: `reflection_handle_direct_hot` with and without its import line differs by 16.8 ms
    with the JIT and 13.0 ms with `--no-jit` (5 rounds, p 0.008), and the import alone costs about
    15 ms per process start (`docs/spikes/MYT-562-import-free-reflection.md`). The per-call figures
    are differences, so they do not change.

## Results

| Variant | JIT ms | per call over V1 | `--no-jit` ms | per call over V1 |
|---|---:|---:|---:|---:|
| V1 direct | 557.9 | 0 | 1228.1 | 0 |
| V2 invoke | 1602.9 | 871 ns | 1928.6 | 584 ns |
| V3 bound (`.mt`) | 1699.8 | 952 ns | 2818.0 | 1325 ns |
| V5 lambda | 961.3 | 336 ns | 1623.5 | 330 ns |
| V4 native | 1647.2 | 908 ns | 2439.9 | 1010 ns |
| V2′ (V4's exe) | 1665.6 | 923 ns | 1942.5 | 595 ns |

| Comparison | JIT | `--no-jit` |
|---|---|---|
| V4 native / V2′ (same exe, same tree) | 0.989 (p = 0.024) | **1.256** (p = 0.008) |
| V3 bound / V2 invoke | 1.060 (p = 0.008) | **1.461** (p = 0.008) |
| V2′ / V2 (two exes, two trees) | 1.039 (p = 0.008) | 1.007 (p = 0.587) |
| (V2 − V1) / (V5 − V1) | 2.59 | 1.77 |

The patch only removes a copy, yet V2′ reads 3.9% slower than V2 with the JIT. That is the noise
between two exes run from two trees, so V4 is compared with V2′ (the same exe and tree), not with V2.

### Where `Method.invoke`'s time goes

V2 against V2n, from one directory with one exe, 5 alternating rounds:

| Tier | V2 invoke ms | V2n native ms | ratio | saved per call |
|---|---:|---:|---:|---:|
| JIT | 1579.2 | 1001.8 | 0.634 (p = 0.008) | 481 ns |
| `--no-jit` | 1937.7 | 1271.7 | 0.656 (p = 0.008) | 555 ns |

The `.mt` frame of `Method.invoke`, whose body is only `return __reflect_methodInvoke(this,
instance, args);`, costs about as much as all the reflective work behind it. A pre-bound handle
skips `resolveMirror`, the access check and the receiver walk. That saved 1% with the JIT (V4 vs
V2′). Any `.mt` wrapper a handle adds costs more than it saves: V4's `call` and V3's `call` are
both a further `.mt` frame, hence +26% and +46% in the interpreter.

## Deliverable 2: what a VM-level handle (a `Method` as a real lambda value) would touch

Today a lambda cannot point at a method body:
- Lambda arguments start at slot 0, while a method body expects its receiver there
  (`VirtualMachineInteropConstruct_Args.cpp:26`, `VirtualMachineInteropResolved.cpp`
  `enterResolvedFrame`).
- `BytecodeLambda::capturedThis` (`ExecutionContext.hpp:93`) only sets `frame.thisInstance`
  for `this` inside a lambda body (`ObjectExecutor_MethodsSpecial.cpp:56`,
  `VirtualMachineInteropConstruct_Args.cpp:86`). It is a `shared_ptr<ObjectInstance>`, so it
  cannot hold a value object or a boxed primitive receiver.

**Dispatch points** (every one would need a "bound method" branch):
- The interpreter's `CALL_METHOD` lambda branch (`ObjectExecutor_MethodsDispatch.cpp:249-251`)
  and `ObjectExecutor::invokeLambdaMethod` (`ObjectExecutor_MethodsSpecial.cpp:20`): arity check,
  program choice, frame setup, boxing from lambda metadata, parameters from slot 0, captures.
- The method inline cache sends lambdas to the full handler (`InlineCacheExecutor_MethodIC.cpp:430`).
- `VirtualMachine::invokeLambda` (`VirtualMachineInteropConstruct_Args.cpp:20,26`), the path the
  JIT takes: `JitHelpers_ObjectCalls.cpp:78,150`, `JitHelpers_ObjectCallIC.cpp:188`. All of them
  run a nested interpreter loop.
- `ScriptAPI::callLambda` (`ScriptAPI.cpp:179`).
- `utils::resolveLambdaProgram` (`LambdaProgram.hpp:31`). It falls back to the caller's program
  when the defining one was unloaded, which is wrong for a method body; it would need the target's
  program tag.

**Frame-sensitive sites** (only if the handle ran as a lambda frame):
- `originatingLambda` turns slots at or above the parameter count into captures
  (`VariableExecutor.hpp:139,223,290,316`, `ExecutionContext.hpp:226,391`).
- OSR refuses lambda frames (`OSRManager.cpp:269-280`).
- The fused IC bails out on them (`InlineCacheExecutor_FusedIC.cpp:42`).
- Exception tables and the debugger's variable inspector key on lambda frames.

**No change needed:**
- `FunctionExecutor::convertLambdaArgumentsToInterfaces` passes lambdas through untouched
  (`FunctionExecutor_Lambda.cpp:136-141`).
- Lambda creation (`LambdaExecutor.hpp`).

**The shape that would work,** if a VM-level handle is ever wanted: a lambda value that carries a
`ResolvedCallTarget` and a receiver. Each dispatch point above sends it down the method path
(`invokeResolved`) instead of the lambda path, so its frames are ordinary method frames and the
frame-sensitive sites do not change.

## Deliverable 3: recommendation

- **Library-level handle (`Method.bind`): no.**
  - As `.mt` (V3) it is 6% (JIT) and 46% (`--no-jit`) slower than `invoke`.
  - Backed by a native (V4) it is 1% faster with the JIT and 26% slower without.
  - Both pay for the `.mt` frame of `call`.
  - API parity with Java's `bindTo` alone does not justify a handle that is slower than the
    method it wraps.
- **VM-level handle: no, not now.**
  - Its ceiling (V5) saves 535 ns (JIT) / 254 ns per call over `invoke`: 2.59× / 1.77× of
    V5 − V1, under the 3× bar set before measuring.
  - No script framework needs a `Method` where a function value is expected.
  - The wrapper-frame fix below brings JIT `invoke` to 1002 ms against the lambda's 961 ms with
    no new kind of value.
- **What would reopen it:** a framework that must pass a `Method` where a lambda is expected (an
  API need, not a speed one), or a measured hot consumer after the follow-up lands.

## Deliverable 4: sharing `ResolvedCallTarget` with MYT-408

- **Targets are already shared.** `VirtualMachine::resolveDeclaredTarget` and
  `resolveOverrideTarget` (`VirtualMachineCallTargets.cpp:172,191`) build every
  `ResolvedCallTarget`, and each method definition caches its target per program tag.
- **The rule for which one to use is not shared.** "An instance method that is not final and not
  private dispatches on the receiver's class" lives only in the private
  `InvocationBinder::targetFor` (`InvocationBinder.cpp:212-233`).
  - MYT-408 should extract it as
    `VirtualMachine::resolveMethodTarget(const MethodDefinition&, const std::string& declaringName,
    const ClassDefinition* receiverClass)`, and `targetFor` keeps only its per-plan memo.
  - Then a host handle and `Method.invoke` cannot disagree on which override runs.
- **Staleness:** a target is valid for the VM program tag it was resolved under, and **any**
  library load changes the tag.
  - `InvocationPlan` therefore re-resolves when `isCurrent` fails.
  - A host handle that only stores the target would be rejected after every library load. MYT-408
    should keep `(MethodDefinition, declaringName, receiverClass)` beside the target, re-resolve
    after a library load, and reject only after a rebuild or `loadFromProgram` (its acceptance
    criteria).
- **The target copy:** `BoundInvocation` holds the target by value, which copies two strings per
  call (`InvocationBinder.hpp:31-36`, `.cpp:256`). Holding it by reference is safe:
  `invokeResolved` reads `isAsync` before the callee runs and nothing after
  (`VirtualMachineInteropResolved.cpp` `runResolvedMethod`), so a nested call that re-resolves
  the plan's cached target cannot change what the outer call uses. Its gain was below the noise of
  this setup.

## Follow-up story (MYT-659)

**Title:** `Method.invoke` without its wrapper frame

**User story:** As a library author calling `Method.invoke` in a hot loop, I want the call to
skip the one-line `.mt` wrapper, so that a reflective call costs about what a lambda call costs.

**Evidence:** MYT-560. Calling `__reflect_methodInvoke` directly instead of `Method.invoke` saves
481 ns per call with the JIT and 555 ns without: 35% and 34% of
`reflection_handle_invoke_hot`. With the JIT that is 1002 ms against the lambda ceiling's 961 ms.

**Acceptance criteria:**
1. A call to `Method.invoke(receiver, args)` on a receiver statically typed `Method` runs the
   invoke native without pushing a frame for `Method.invoke`, in the interpreter and in JIT code.
   Possible routes: a compiler intrinsic, as `getClass()` became one in MYT-547, or the compiler
   or JIT inlining a method whose body only forwards its parameters to a native. Pick one with a
   measurement.
2. Calls through a subclass that overrides `invoke` still run the override (or `Method` becomes
   `final`, with a CHANGELOG note).
3. Exception types and messages are unchanged: `IllegalArgumentException`,
   `IllegalAccessException`, `InvocationTargetException`. Stack traces show the caller's line
   where they showed `Method.invoke`'s, documented in `reflect.md`.
4. Check the other one-line `lib/reflect` wrappers too (`Field.get`/`set`,
   `Constructor.newInstance`) and record which ones take the same route.
5. `reflection_handle_invoke_hot` is at least 30% faster in both tiers;
   `reflection_invoke_hot` and `reflection_static_invoke_hot` improve; no benchmark regresses
   by 3% or more (p < 0.05).
6. Optional: `BoundInvocation` holds the plan's target by reference (safe, see Deliverable 4).
7. `--tests` and `--tests --no-jit` pass; `.mtc` output is unchanged (no format change).

**Size:** S–M. **Relates to:** MYT-560, MYT-408 (the `resolveMethodTarget` extraction belongs
there).

## Outcome (MYT-659, 2026-12-19)

The follow-up landed on branch `MYT-659-560-562` as a table-driven compiler intrinsic, not as
inlining: a call of `Method.invoke`, `Constructor.newInstance`, `Field.get` or `Field.set` on a
receiver typed `Method`, `Constructor` or `Field` compiles to `CALL <native>` with the receiver as
its first argument (`StdlibContract.hpp` `reflect::FORWARDERS`,
`vm/compiler/types/ReflectForwarderIntrinsic`). The four wrappers are `final`.

- **Why not the other routes.** A bytecode pass rewriting `CALL_METHOD` emits the same instruction,
  so it measures the same. Eliding the frame at run time in the inline cache misses on the first call
  at a site, so a stack trace would differ between a cold and a warm site, and it touches every
  dispatch point in both tiers.
- **Also landed:** JIT code caches a native callee per call site (`jit_call_function_ic`, as
  `CALL_STATIC` did), the interpreter no longer copies a native's name on every call, and
  `BoundInvocation` holds the plan's target by reference (Deliverable 4).
- **Stack traces:** the frame of the invoked method now names the line of the reflective call (a
  resolved frame entered from script code returns to the caller's instruction), where the
  `Method::invoke` frame used to.

A/B of the HEAD Release build (`01194ba2`) against the branch, 5 alternating rounds, P-cores
pinned, median of the run medians in ms (p 0.008 for every row except the lambda and V1 with
`--no-jit`, which did not move):

| Variant | JIT before | JIT after | `--no-jit` before | `--no-jit` after |
|---|---:|---:|---:|---:|
| V1 direct | 583.3 | 551.5 | 1228.4 | 1233.0 |
| V2 invoke | 1797.2 | **950.7** | 2011.6 | **1229.8** |
| V3 bound (`.mt`) | 1905.6 | 1673.8 | 2824.1 | 2098.6 |
| V5 lambda | 968.8 | 969.0 | 1642.2 | 1637.3 |

- **Per call over V1:** `invoke` went from 1012 ns to 333 ns with the JIT (the lambda: 348 ns), and
  from 653 ns to about 0 with `--no-jit` (the lambda: 337 ns). Against V2n's 0.634 / 0.656, the
  intrinsic reached 0.529 / 0.611 of the old time; the per-site native cache gives the extra.
- **Not covered:** an async method invoked this way that suspends on a pending await never resumes,
  or resumes with a wrong local, before and after this change (MYT-716, canary
  `reflection/pass/invokeAsyncSuspendsResumes.mt`). Its frame keeps the old return address.
- **The decision stands:** no handle API is needed. A reflective call now costs what a lambda call
  does with the JIT, and less with `--no-jit`.
