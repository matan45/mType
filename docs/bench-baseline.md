# mType Interpreter Baseline

Committed min wall-clock numbers from `mType.exe --benchmark`.
See `docs/benchmarks.md` for how to update.

Only the most recent run is kept here; prior runs live in git history
(`git log -p docs/bench-baseline.md`).

## 2026-12-04 — baseline refresh on branch MYT-568

- Machine: dev machine (Windows 11 Home), Intel Core i9-14900HX
  (8 P-cores + 16 E-cores, 32 logical processors), on AC power, Windows
  "Balanced" power plan.
- Commit: `c32b5cad` on branch `MYT-568` (off MYT-567 @ `15ee8843`). MYT-568
  adds six collection/stream benchmarks ahead of the MYT-573 base-class
  refactor. It changes no runtime, JIT or library code.
- Build: Release x64, MSVC v145 (`mType.exe` SHA-256 `cff15cd2…fbb8ee`).
- Invocations, back to back, 21:20–21:30 local time:
  - `mType.exe --benchmark --jit-stats` (jit=on, warmup=1, measured=3): 115 s wall.
  - `mType.exe --benchmark --no-jit` (jit=off, warmup=1, measured=3): 443 s wall.
- **Provisional: the machine was not idle.** Another session was editing and
  building this checkout during these runs.
  - **Build overlap.** Its C++ build wrote object files from 21:20 to 21:23,
    overlapping the JIT-on run.
  - **Library edits.** It edited `lib/*.mt` at 21:24, during the `--no-jit`
    run. `git diff` shows those edits are comments only, so the scripts
    compiled to the same bytecode and every checksum matched.
  - **Effect on JIT-on times.** The build load may have inflated some of
    them. The evidence says the effect was small:
    - Three new benchmarks had a comparable single-file run earlier that
      evening, before the other session's build. Their JIT-on medians match
      it within 8%.
    - All six `--no-jit` medians match that evening's integration-suite
      timings within 4%.
  - **Solo and recheck runs.** These (below) ran after 21:30 while the other
    session was running test suites; treat them the same way.

  Rerun on an idle machine before relying on any movement under about 10%.
- **Pinned to the P-cores.** Both runs used affinity mask `0xFFFF` (logical
  processors 0–15, EfficiencyClass 1 on this CPU), inherited from the
  launching shell:

  ```powershell
  [Diagnostics.Process]::GetCurrentProcess().ProcessorAffinity = [IntPtr]0xFFFF
  ```

  An unpinned run of the same binary earlier the same evening ran about 2×
  slower from the fourth script onward (211 s and 892 s wall). That fits
  Windows moving the benchmark thread onto an E-core, and pinning removed it,
  so that run was discarded. Earlier sections did not record affinity.
- Correctness: no `[FAILED]` rows in either tier. Each of the six new
  benchmarks printed its `.expected` checksum on all four runs (warmup + 3) in
  both tiers.
- No prior number, so excluded from the movement tables:
  - `field_compare_hot` (MYT-611)
  - `value_class_array_field_write` (MYT-612)
  - the six MYT-568 scripts
- This is the first `--no-jit` summary in this file. See the Notes on how it
  relates to MYT-451's interpreter-tier record.

### New in MYT-568: collections and streams before MYT-573

The JIT-on and `--no-jit` columns are medians from the summaries below,
measured inside the full suite. The "Solo" columns run the same file on its
own (`--benchmark=<file>`, same binary and pinning) for a like-for-like check
when MYT-573 re-measures one file. All times are in ms.

| Benchmark | Path under test | Sizes | JIT on | `--no-jit` | Solo JIT on | Solo `--no-jit` |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| `collection_foreach_lambda_hot` | `xs.stream().forEach(Consumer<Int>)`; no collection has `forEach` until MYT-574 | M = 1000, N = 500 | 1023.09 | 2544.22 | 1028.33 | 2678.03 |
| `list_sort_hot` | `ArrayList<Int>.sort(lambda)` (was `sortWith`) → `SortUtils::quicksort` | random 2000 × 10 rounds; sorted and reversed 300 × 4 rounds | 1909.45 | 792.13 | 1910.51 | 825.45 |
| `stream_distinct_hot` | `stream().distinct().count()` | **M = 8** (4 values × 2), N = 5000; MYT-254 limit, see below | 332.79 | 523.75 | 335.57 | 545.00 |
| `map_iteration_hot` | keys and `entryIterator()` over `HashMap<Int,Int>` (native store) and `HashMap<GridKey,Int>` (script path) | 32 × 32 = 1024 entries per map, N = 40 | 1228.49 | 1656.96 | 1318.45 | 1659.28 |
| `stream_collect_hot` | `stream().toArray()`, the only collecting terminal today | **M = 8**, N = 25000; MYT-254 limit, see below | 328.26 | 1078.74 | 344.17 | 1085.10 |
| `list_iface_iteration_hot` | explicit `Iterator<Int>` through a `List<Int>`-typed variable | M = 1000, N = 2000 | 1431.59 | 6130.85 | 1477.03 | 6293.80 |

**Stream inner-sequence size (MYT-254).** Both stream benchmarks use M = 8,
the size `stream_pipeline_hot` has always run at.
`docs/limitations.md:26` still says depth-2 OSR stream pipelines can hang at
"~6 or more elements". Jira marks MYT-254 Done. On this code, M = 16
completes with output identical to `--no-jit` for `stream_distinct_hot`,
`stream_collect_hot` and `stream_pipeline_hot`. M stays at 8 so the numbers
compare with `stream_pipeline_hot`. Sequences this small under-represent real
pipelines, so compare these two rows only with runs at the same M.

### Re-measured after MYT-571..579 (2026-12-05, branch MYT-571-580)

The library was A/B tested with one exe, so there is no code-placement noise. Each run used the same benchmark scripts, the pre-epic library (`git archive HEAD`) against the new one, pinned to the P-cores. The figures are the min of 3, in ms.

| Benchmark | JIT before | JIT after | `--no-jit` before | `--no-jit` after | Story |
|---|---|---|---|---|---|
| `list_sort_hot` | 1788 | 447 (−75 %) | 745 | 480 (−36 %) | MYT-576 stable iterative merge sort |
| `stream_collect_hot` | 311 | 591 (+90 %) | 924 | 1010 (+9 %) | MYT-578 |
| `stream_distinct_hot` | 287 | 341 (+19 %) | 449 | 577 (+29 %) | MYT-579 |
| `list_iface_iteration_hot` | 1376 | 2766 (+101 %) | 5278 | 5392 (+2 %) | MYT-625 |
| `collection_foreach_lambda_hot` | 896 | 1364 (+52 %) | 2175 | 2263 (+4 %) | MYT-625 |
| `map_iteration_hot` | 1039 | 1294 (+25 %) | 1404 | 1624 (+16 %) | MYT-625 |

Two separate costs are folded into these numbers:

- **Compile time.** A script that only imports `ArrayList` and streams takes 49 ms before and 180 ms after in benchmark mode; the import closure grew from 1731 to 2921 lines. The peephole pass was quadratic and is fixed, and the remaining gap is under investigation.
- **JIT bailouts.** The JIT rejects any function containing `THROW` or `TRY_BEGIN`. Since the fail-loud contracts landed, 135 of 314 collection, iterator and stream methods contain one, including `ArrayList.get`/`add`/`set` and every iterator's `next()`. In `stream_collect_hot` the number of calls the interpreter handles rose from 52,682 to 376,745. The last three rows come from a 2-round run and are tracked in MYT-625.

**After MYT-625** (the JIT compiles `THROW`), the same A/B with the fixed exe, JIT tier:

| Benchmark | Pre-epic library | New library |
|---|---|---|
| `list_iface_iteration_hot` | 1376 | 1479 (+7.5 %) |
| `collection_foreach_lambda_hot` | 899 | 1003 (+11.5 %) |
| `map_iteration_hot` | 1034 | 1247 (+21 %) |
| `stream_collect_hot` | 307 | 496 (+61 %) |
| `stream_distinct_hot` | 288 | 320 (+11 %) |
| `list_sort_hot` | 1793 | 443 (−75 %) |

Compile time accounts for about 130 ms of each "new library" figure. Two later fixes cut it: jump threading had been walking a jump cycle across the whole program, and native function metadata had uninitialized counts. A cold `import ArrayList` script now takes about 98 ms (it was a bimodal 90–160 ms; the pre-epic library takes 49 ms). Moving the stream terminals' loops out of their `try` (an experiment) gained nothing, so that change was not made.

### Re-measured after MYT-596..626 (2026-12-05, branch MYT-596-626)

Exe A/B on one library: the build at the start of the branch (`0689b44e`) against the final tree, both linked from the same Release objects plus the changed translation units (a scratch build, not the release binary). Whole suite with `--benchmark`, two JIT rounds and one `--no-jit` round, alternating, pinned to the P-cores, idle machine. Figures are the min of the per-run `min` column, in ms. Provisional until the suite is rerun on a release build.

**New row** (MYT-620 housekeeping). `list_iface_foreach_hot` is the for-each companion of `list_iface_iteration_hot`: the same data through a `List<Int>`-typed variable, lowered to `GET_ITERATOR` / `ITERATOR_HAS_NEXT` / `ITERATOR_NEXT` instead of interface calls.

| Benchmark | Path under test | Sizes | JIT on | `--no-jit` | Solo JIT on | Solo `--no-jit` |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| `list_iface_foreach_hot` | `for (Int x : xs)` over a `List<Int>`-typed variable | M = 1000, N = 2000 | 319.68 | 4898.62 | 321.12 | 4895.14 |
| `list_iface_iteration_hot` (same run, for comparison) | explicit `Iterator<Int>` | M = 1000, N = 2000 | 1450.52 | 5050.84 | | |

**Whole suite** (rerun on the final tree, which also holds MYT-631 and MYT-628): geomean final / start is 0.933 with the JIT (73 scripts) and 0.988 with `--no-jit` (one round).

| Benchmark | JIT before | JIT after | Cause |
|---|---|---|---|
| `arithmetic_tight_loop` | 83.7 | 31.2 (−63 %) | MYT-613: the pending-exception test at each loop head is inline, not a helper call |
| `int_only_arith_hot` | 39.0 | 17.5 (−55 %) | same |
| `bitwise_tight_loop` | 76.0 | 51.7 (−32 %) | same |
| `short_circuit_chain` | 68.6 | 53.5 (−22 %) | same |
| `for_each_loop` | 175.2 | 135.5 (−23 %) | MYT-626 and MYT-628: about 40 ms less compile time |
| `collections_hash_hot` | 359.7 | 285.5 (−21 %) | compile time; the same test after each call |
| `list_iface_foreach_hot` | 356.2 | 314.3 (−12 %) | compile time |
| `value_class_mut_hot` | 465.3 | 652.7 (+40 %) | MYT-631: the benchmark does other work now (below) |

- **`value_class_mut_hot` (MYT-631).** `c.bumpAndGet()` used to run on a copy that was dropped, so the counter stayed at 0 and the total was N. The changed value is written back into `c` now, and the total is 1 + 2 + ... + N. Each call builds an instance from the value object, calls, allocates a value object from the instance and stores it: 652.7 ms against 465.3 with the JIT, 2678 against 2334 with `--no-jit`. A method that only reads `this` is compiled as before (`inline_value_object_hot`: 170 ms before, 171 ms after).
- **Compile time (MYT-626, MYT-628).** A script that imports `ArrayList` and calls one stream runs in about 50 ms cold (96 ms at the start of the branch, 57 ms after MYT-626, 49 ms before MYT-563). MYT-628 took the peephole pass from six rounds to two. Every benchmark that imports a collection carries that difference in its figure.
- **Link layout moves the call-dispatch benchmarks by 10 %.** `method_dispatch` and `deep_inheritance_hot` measured 86 and 72 ms on one build of this branch and 96 and 81 ms on the final one, with identical bytecode and no change on their path. Linking the final build's objects in reverse order gives 90 and 75 ms. An earlier version of this section listed `method_dispatch` as 14 % faster; that was the layout of that build. Other differences in the suite run behave the same way. `recursive` and `object_alloc_nested` (+6 % with the JIT there) are within 1.5 % of their starting figures in the reverse-order link. Ten `--no-jit` scripts were 5 % to 9 % slower in the one `--no-jit` round; the six that were rerun (`pattern_match_hot`, `async_await_chain`, `string_interpolation_hot`, `static_call_hot`, `boxed_bool_dispatch_hot`, `arithmetic_tight_loop`) are at or below their starting figures in the reverse-order link of the same objects. The other four (`function_call_medium_hot`, `switch_dispatch_hot`, `lambda_call_hot`, `try_catch_finally_hot`) were not rerun.
- **Rule of thumb.** Treat a single-digit difference between two builds as noise until a second link order, or several builds, agree. Environment size (which shifts stack and heap addresses) does not move these figures: 18 paddings gave 95 to 99 ms on one exe and 86 to 88 ms on the other.
- **Run-to-run.** One exe measured 1436 and 1564 ms on `list_iface_iteration_hot` in two rounds of the same session.

### New in MYT-564: queues and ordered maps (2026-12-06, branch MYT-596-626)

Scratch build of the branch (not the release binary), `--benchmark=<script> --benchmark-iterations=7`, pinned to the P-cores, idle machine. Median of the 7 measured iterations, in ms. The pairs share one workload, so each row compares implementations, not builds.

| Benchmark | Path under test | Sizes | JIT on | `--no-jit` |
| --- | --- | --- | ---: | ---: |
| `queue_arraydeque_hot` | FIFO through `Queue<Int>`: `ArrayDeque` ring buffer | 200000 rounds, steady size 32 | 650.76 | 1729.31 |
| `queue_arrayqueue_hot` | same workload, `ArrayQueue` | same | 649.83 | 1762.71 |
| `queue_linkedlist_hot` | same workload, `LinkedList` | same | 1863.96 | 4282.80 |
| `map_hashmap_int_hot` | put / get / remove / getKeys through `Map<Int, Int>`, `HashMap` (native store) | 2000 keys, 200 rounds | 376.00 | 627.31 |
| `map_linkedhashmap_int_hot` | same workload, `LinkedHashMap` (pure `.mt`, insertion order) | same | 1297.48 | 3119.58 |

- `ArrayDeque` first measured about 990 ms with the JIT: its end operations called a shared private helper. With the bodies inlined it matches `ArrayQueue` (MYT-584).
- `LinkedHashMap` is 3.4x slower than `HashMap` with the JIT and 5.0x without: an index `HashMap<K, Int>` plus ordered arrays, all in mType code, against a native store (MYT-585). The factor is in the collections docs.

### New in MYT-539: reflection baseline before the MYT-536 rewrite (2026-12-12, branch MYT-538-540)

Release binary of 2026-12-11 (no reflection change since), `--benchmark=<script> --benchmark-iterations=7`, pinned to the P-cores, idle machine. Median of the 7 measured iterations, in ms. Taken before MYT-540 moved reflection state into the Environment, so later stories of epic MYT-536 compare against these rows.

| Benchmark | Path under test | Sizes | JIT on | `--no-jit` |
| --- | --- | --- | ---: | ---: |
| `reflection_lookup_hot` (reference) | `getDeclaredField` + 2x `getMethod` | 200000 iterations | 1393.30 | 2506.35 |
| `reflection_invoke_hot` | `Method.invoke` of an instance method, from a shallow frame and from 64 frames deeper | 5 rounds x 120000 invokes per depth | 1723.77 | 2427.62 |
| `reflection_static_invoke_hot` | raw `__reflect_invokeStaticMethod` (until `Method.invoke(null, ...)`, MYT-550) | 2400000 invokes | 1508.34 | 2221.44 |
| `reflection_newinstance_hot` | `Constructor.newInstance`, non-trivial constructor | 800000 objects | 1221.77 | 2071.30 |
| `reflection_field_getset_hot` | `Field.set` + `Field.get` on a reference field | 900000 iterations | 1442.07 | 2467.31 |
| `reflection_getclass_hot` | `obj.getClass()` (native path through `ScriptAPI::getClass`) | 450000 calls | 1594.30 | 1897.25 |
| `reflection_discovery_scan` | `forName` + `getDeclaredMethods` + annotation lookups, the `lib/mtest` TestRunner scan | 3750 rounds x 6 classes | 1666.11 | 2269.84 |

- **Call depth does not change the cost of an invoke** since MYT-643 stopped copying the call stack per call: the `reflection_invoke_hot` workload with `DEPTH` 0 against 256 measured 1701 against 1706 ms with the JIT and 2471 against 2444 ms with `--no-jit` (5 iterations). Before MYT-643 the deep half would have copied about 27 KB per call at depth 64.
- `reflection_invoke_hot` drives its loops from static methods. A top-level function that calls a void top-level function crashes once the JIT compiles it (heap corruption, every build since 2026-12-04; MYT-646), so the first draft with top-level helpers could not run with the JIT.
- **MYT-540 (per-Environment reflection context) costs nothing measurable.** A scratch build of the pre-MYT-540 source and the MYT-540 build, compiled the same way, both run from the same directory (7 iterations, P-cores): JIT -2.8 % (`reflection_newinstance_hot`) to +0.6 %, `--no-jit` -1.5 % to +0.8 % across the seven rows. Reversing the link order of either build moves rows by up to 2 %.
- **Run both builds from the same directory.** The same exe ran `reflection_invoke_hot --no-jit` 5-6 % slower from the scratch shadow tree (`shadow\bin\mType\Release\x64`) than from `bin\` (2586 against 2437 ms, 2595 against 2459 ms), which first read as a regression.

### MYT-541..543: typed reflection errors, definition-keyed members, interned mirrors (2026-12-13, branch MYT-541-543)

A/B of two scratch builds compiled the same way: the control is the same 108 translation units built from HEAD `ada10126` (`build.bat --src`), the candidate the branch. Both exes run from the same directory, alternating, 5 rounds of the default iterations, pinned to the P-cores; each exe runs from a tree with its own `lib/reflect` (the new library needs the new natives). Median of the 5 run medians in ms; p is an exact two-sided permutation test on the run medians (the smallest possible p with 5 + 5 runs is 0.008).

| Benchmark | JIT ctl | JIT new | ratio | `--no-jit` ctl | `--no-jit` new | ratio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `reflection_lookup_hot` | 1410.95 | 841.39 | 0.596 | 2488.67 | 1199.27 | 0.482 |
| `reflection_invoke_hot` | 1748.67 | 1736.10 | 0.993 | 2388.89 | 1996.40 | 0.836 |
| `reflection_static_invoke_hot` | 1500.45 | 1492.61 | 0.995 | 2261.26 | 2209.87 | 0.977 |
| `reflection_newinstance_hot` | 1222.03 | 1162.31 | 0.951 | 2102.89 | 1675.48 | 0.797 |
| `reflection_field_getset_hot` | 1469.47 | 1261.27 | 0.858 | 2519.36 | 1795.78 | 0.713 |
| `reflection_getclass_hot` | 1580.99 | 1178.12 | 0.745 | 1948.51 | 1557.06 | 0.799 |
| `reflection_discovery_scan` | 1614.76 | 1307.84 | 0.810 | 2281.04 | 1858.23 | 0.815 |
| `arithmetic_tight_loop` | 32.20 | 31.89 | 0.990 | 2401.25 | 2236.53 | 0.931 |
| `method_dispatch` | 91.86 | 92.40 | 1.006 | 1416.87 | 1391.16 | 0.982 |
| `object_alloc` | 318.69 | 313.90 | 0.985 | 1493.50 | 1458.03 | 0.976 |
| `collection_foreach_lambda_hot` | 869.71 | 880.39 | 1.012 | 2116.55 | 2114.03 | 0.999 |
| `exception_throw_hot` | 741.93 | 749.17 | 1.010 | 659.75 | 651.29 | 0.987 |
| `try_catch_finally_hot` | 359.33 | 349.28 | 0.972 | 546.35 | 521.34 | 0.954 |
| `string_build_call_hot` | 101.75 | 100.06 | 0.983 | 127.00 | 125.30 | 0.987 |

- **Interned mirrors remove most of the per-lookup cost.** `Class.getField`/`getMethod` now return the canonical object from one native call instead of building a wrapper whose constructor ran in the VM (`new Field(...)` called `super()`), so `reflection_lookup_hot` is 40 % (JIT) and 52 % (`--no-jit`) faster; `getClass()` no longer calls the script's `Class.forName`. Field get/set, invoke and newInstance pass the mirror itself and read its record through a pointer.
- No row regresses by 3 % or more with p < 0.05 (MYT-543 acceptance). The largest increases, `collection_foreach_lambda_hot` and `exception_throw_hot` with the JIT (+1.2 %, +1.0 %), touch no changed code; they are within the 2 % that link order alone moves these builds.
- A first candidate read `reflection_static_invoke_hot --no-jit` +9.1 %: the MYT-542 subclass check on the int native built a heap vector of the class chain and looked the declaring class up on every call. A same-handle fast path and an allocation-free walk took it to -2.3 %.
- After the A/B, `reflection_getclass_hot` compares the Class objects with `==` instead of `getNativeHandle()`; that version measured 1168.67 ms (JIT) and 1305.83 ms (`--no-jit`), so its later rows are not comparable with the table above.

### MYT-547..549: getClass built in, resolved interop targets, load-path parity (2026-12-15, branch MYT-547-549)

A/B of two scratch builds compiled the same way: the control is the same ~355 translation units built from HEAD `50d9f5b1` (`build.bat --src`), the candidate the branch (as committed in `a73c1ebf`). Both exes in the same directory, alternating, pinned to the P-cores; the control runs from a tree with HEAD's `lib`, the candidate from the new one. Median of the run medians in ms; p is an exact two-sided permutation test on the run medians. Rows marked † were re-measured after the two hot-path fixes below (7 rounds; `--no-jit` 5); the others are from the first pass (5 rounds), whose code paths the fixes do not touch.

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `reflection_getclass_hot` | 1375.35 | 97.95 | 0.071 | 0.008 | 1519.65 | 247.34 | 0.163 | 0.008 |
| `reflection_static_invoke_hot` | 1509.99 | 1183.85 | 0.784 | 0.008 | 2429.62 | 1980.45 | 0.815 | 0.008 |
| `reflection_invoke_hot` † | 1660.03 | 1673.15 | 1.008 | 0.273 | 1989.90 | 1882.25 | 0.946 | 0.008 |
| `reflection_newinstance_hot` † | 1198.61 | 1247.02 | **1.040** | 0.001 | 1691.26 | 1672.05 | 0.989 | 0.357 |
| `reflection_field_getset_hot` † | 1328.39 | 1384.12 | **1.042** | 0.002 | 1907.30 | 1885.98 | 0.989 | 0.635 |
| `reflection_lookup_hot` † | 871.23 | 906.28 | **1.040** | 0.003 | 1280.04 | 1277.47 | 0.998 | 0.627 |
| `reflection_discovery_scan` † | 1304.60 | 1316.22 | 1.009 | 0.002 | 1892.00 | 1879.10 | 0.993 | 0.032 |
| `exception_throw_hot` † | 732.70 | 744.52 | 1.016 | 0.005 | 630.55 | 622.09 | 0.987 | 0.024 |
| `object_alloc` | 333.28 | 315.95 | 0.948 | 0.008 | 1462.66 | 1456.20 | 0.996 | 0.452 |
| `object_alloc_nested` | 730.87 | 715.43 | 0.979 | 0.016 | 3781.96 | 3718.73 | 0.983 | 0.214 |
| `method_dispatch` | 91.37 | 88.50 | 0.969 | 0.008 | 1355.30 | 1363.86 | 1.006 | 0.357 |
| `function_call_hot` | 89.27 | 89.87 | 1.007 | 0.143 | 1093.86 | 1092.66 | 0.999 | 0.738 |
| `collections_hash_user_class_hot` | 348.49 | 349.73 | 1.004 | 0.460 | 748.19 | 742.63 | 0.993 | 0.786 |

- **`getClass()` is 14x (JIT) and 6x (`--no-jit`) faster**: it compiles to one native call (`__reflect_getClassMirror`) instead of a method dispatch that missed every method table before reaching the native fallback (MYT-650's per-call scan) and then went through `ScriptAPI::getClass` and `Class.forName`.
- **Static invoke is 18-22 % faster**: the resolved target (body, program, frame name) is cached on the method definition, so a call no longer builds the qualified name, looks it up and interns the frame name.
- Two fixes after the first pass: `resolveInstanceTarget` copied the cached method lookup (a `shared_ptr` and a heap-allocated qualified name) on every call, and `createObject` made an extra copy of the new instance (`ClassDefinition::findInstanceMethodCachedEntry`, a move). They took `reflection_invoke_hot` from +4.0 % to +0.8 % (JIT) and `reflection_discovery_scan` from +3.3 % to +0.9 %.
- **Open (MYT-549 acceptance not met with the JIT):** `reflection_newinstance_hot`, `reflection_field_getset_hot` and `reflection_lookup_hot` are about 4 % slower with the JIT (p < 0.01) and 0-1 % faster with `--no-jit`. Field get/set and lookup run no changed code. `--jit-stats` is identical for both builds (same hot functions, compiles, OSR). Swapping two functions' order in `VirtualMachineInteropConstruct.cpp` moved `reflection_newinstance_hot` by 1.1 % (control) and 0.4 % (candidate), so the gap is not that kind of placement effect. Not yet tested: the layout change of `MethodDefinition` and `ConstructorDefinition`, whose call-target cache fields sit in the middle of the objects. The common path of the three is the JIT's mini-interpreter running a `lib/reflect` method and calling a native.
- The control `reflection_lookup_hot` read 1139 ms in the first pass and 871 ms in the second; within a pass the alternating runs keep the comparison fair, but this benchmark varies a lot from one session to the next.

### MYT-550..552: exact invocation, exact constructors, InvocationTargetException (2026-12-16, branch MYT-550-552)

Informational: optimizing these paths is deferred to the end of epic MYT-536 (decision of 2026-12-16). A/B of two scratch builds compiled the same way: the control is the same 364 translation units built from HEAD `8431511a` (`build.bat --src ... --git-base`), the candidate those units from the branch (with the two cheap fast paths below). Both exes in the same directory, alternating, 5 rounds, pinned to the P-cores; the control runs from a tree with HEAD's `lib`, the candidate from the new one. Median of the run medians in ms; p is an exact two-sided permutation test on the run medians (0.008 is the smallest possible with 5 + 5 runs). `reflection_static_invoke_hot` was still the raw-native script in both columns; it calls `Method.invoke(null, ...)` since, so its later figures are not comparable.

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `reflection_invoke_hot` | 1751.11 | 1739.28 | 0.993 | 0.548 | 1952.26 | 2024.90 | **1.037** | 0.008 |
| `reflection_static_invoke_hot` | 1216.81 | 1381.09 | **1.135** | 0.008 | 1922.23 | 2075.67 | **1.080** | 0.008 |
| `reflection_newinstance_hot` | 1268.65 | 1356.09 | **1.069** | 0.008 | 1677.71 | 1866.12 | 1.112 | 0.087 |
| `reflection_lookup_hot` | 855.77 | 863.36 | 1.009 | 0.341 | 1217.55 | 1225.55 | 1.007 | 0.008 |
| `object_alloc` | 315.73 | 317.47 | 1.006 | 0.754 | 1399.46 | 1475.27 | **1.054** | 0.008 |
| `object_alloc_nested` | 707.89 | 733.19 | **1.036** | 0.008 | — | — | | |
| `map_hashmap_int_hot` | 371.92 | 383.67 | **1.032** | 0.024 | — | — | | |
| `box_unbox_hot` | 653.19 | 670.39 | 1.026 | 0.008 | — | — | | |

- **Reflective calls pay for the checks**: every `invoke` / `newInstance` now checks the receiver, the argument count and each argument (and converts it) before the call, and wraps the call for `InvocationTargetException`. Instance invoke with the JIT is unchanged because the exact-target cache saves the old name lookup; static invoke (two `int` arguments) and `newInstance` (one object argument) are 7-14 % slower.
- Fast paths already in: an argument of exactly the parameter's class skips the `instanceof` walk, and a constructor's class and type bindings are read once into its plan.
- `createObject` (the JIT's allocation fallback) was split into the constructor choice and a shared `constructNew` for `constructWith`. `object_alloc_nested` and `map_hashmap_int_hot` read +3 % with the JIT. `object_alloc --no-jit` reads +5 %, but that path never reaches `createObject` (the interpreter allocates in `NEW_OBJECT`), so code placement is the likely cause (see the 2026-12-04 note on placement noise). A same-size control was not built.
- An A/A of one exe from the two trees (`src_ctl` vs `shadow`, `object_alloc --no-jit`) differed by 0.5 %.

### MYT-553..555: field access, annotation surface, ABI stamp and old-native removal (2026-12-18, branch MYT-553-555)

A/B of the control (the Release build at HEAD `92f240a6`, run from a `git archive` export of HEAD with HEAD's `lib`) against the candidate (the branch's scratch build, run from the working tree with the new `lib`). Both exes in the same directory, alternating, 5 rounds (7 for `reflect_import_hello`), pinned to the P-cores. Median of the run medians in ms; p is an exact two-sided permutation test on the run medians.

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `reflection_field_getset_hot` | 1476.57 | 1450.78 | 0.983 | 0.238 | 2185.07 | 2097.04 | 0.960 | 0.532 |
| `reflection_getclass_hot` | 120.33 | 116.98 | 0.972 | 0.008 | 262.11 | 261.13 | 0.996 | 0.175 |
| `reflection_invoke_hot` | 1908.45 | 1825.30 | 0.956 | 0.024 | 2166.16 | 2132.64 | 0.985 | 0.008 |
| `reflection_lookup_hot` | 971.12 | 938.24 | 0.966 | 0.016 | 1344.63 | 1315.50 | 0.978 | 0.159 |
| `reflection_newinstance_hot` | 1374.26 | 1346.89 | 0.980 | 0.270 | 1871.60 | 1853.56 | 0.990 | 0.619 |
| `reflect_import_hello` (scratch probe) | 15.33 | 14.23 | 0.928 | 0.001 | 15.36 | 14.03 | 0.913 | 0.001 |

- **No regression.** `Field.set` now checks access, the final rule, the receiver's class and the value's type (MYT-553), yet `reflection_field_getset_hot` is not slower: the plan with the field's one check is built once per `Field`, and the read and write go to the declaring class's slot by index instead of a lookup by name.
- The small gains elsewhere are within the code-placement noise noted on 2026-12-04; they are not claimed as speedups.
- `reflect_import_hello` is a scratch probe (not committed): import `lib/reflect`, then 1000 `Class::forName` lookups. It shows that the ABI check in `Class`'s static initializer costs nothing measurable. The candidate also registers 43 fewer natives.

### MYT-556..558: discovery, reflective arrays, closed-generic member views (2026-12-18, branch MYT-556-558)

A/B of a control built from HEAD `358d7b3b` (`build.bat --src` of a `git archive` export, so both builds are linked the same way; run from the export with HEAD's `lib`) against the candidate (the branch's scratch build, run from the working tree with the new `lib`). Both exes in the same directory, alternating, 5 rounds, pinned to the P-cores. Median of the run medians in ms; p is an exact two-sided permutation test on the run medians (the smallest possible p with 5 + 5 runs is 0.008).

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `array_literal_alloc_hot` | 107.92 | 105.56 | 0.978 | 0.024 | 405.76 | 398.26 | 0.982 | 0.008 |
| `array_multi_get` | 1119.34 | 1112.06 | 0.993 | 0.968 | 2140.06 | 2052.99 | 0.959 | 0.008 |
| `value_class_array_field_write` | 176.15 | 173.77 | 0.986 | 0.008 | 552.63 | 525.53 | 0.951 | 0.008 |
| `list_sort_hot` | 194.87 | 192.39 | 0.987 | 0.206 | 381.15 | 375.80 | 0.986 | 0.532 |
| `collection_foreach_lambda_hot` | 893.72 | 889.06 | 0.995 | 0.230 | 2066.11 | 2070.61 | 1.002 | 0.556 |
| `reflection_lookup_hot` | 871.99 | 806.98 | 0.925 | 0.008 | 1233.55 | 1226.37 | 0.994 | 0.659 |
| `reflection_invoke_hot` | 1644.55 | 1628.57 | 0.990 | 0.008 | 1941.81 | 1926.11 | 0.992 | 0.008 |
| `reflection_field_getset_hot` | 1268.01 | 1284.98 | 1.013 | 0.008 | 1831.96 | 1833.49 | 1.001 | 0.579 |
| `reflection_getclass_hot` | 103.15 | 102.87 | 0.997 | 0.794 | 248.38 | 244.86 | 0.986 | 0.040 |
| `reflection_newinstance_hot` | 1240.02 | 1210.82 | 0.976 | 0.016 | 1693.03 | 1670.08 | 0.986 | 0.103 |

- **No regression of 3 % or more.** The array rows cover the shared multi-array row read (`NativeArrayAccess::multiArrayElement`, now used by the JIT and `Array.get`); the store path itself is unchanged (reflection calls the same `checkStore`). `collection_foreach_lambda_hot` covers the larger `ClassDefinition` (its origin is the last member, so no hot field moved). The reflection rows cover the member views of MYT-558: a lookup through an open or non-generic class takes the fast path (no projection), and a view is memoized per (queried class, declaring class).
- `reflection_field_getset_hot` is 1.3 % slower with the JIT (p 0.008) and unchanged with `--no-jit`; within the code-placement noise noted on 2026-12-04. The gains elsewhere are not claimed as speedups.
- **New:** `reflection_array_getset_hot` (MYT-557; `Array::set` on an `int[64]` and an `Animal[64]`, `Array::get`, `Array::getLength`, 400000 rounds): 1132.95 ms JIT, 986.58 ms `--no-jit` (median of the default iterations, candidate only).
- **Changed:** `reflection_discovery_scan` now finds its six suites each round with `Library::findClassesWithAnnotation` (a registry scan) instead of a fixed list of names (MYT-556); its output gains `suites=22500`. Candidate 1331.14 ms JIT, 1945.58 ms `--no-jit`; the old workload on the control 1343.50 / 1925.38 ms. The rows of earlier sections measured the old workload.

### MYT-559..561: Json on the reflection core, method-handle and proxy spikes (2026-12-18, branch MYT-559-561)

A/B as for MYT-556..558:
- **Control:** built from HEAD `ed6dc9ef` with `build.bat --src` of a `git archive` export, compiling the same translation units the branch changes, run from the export with HEAD's `lib`.
- **Candidate:** the branch's scratch build, run from the working tree.
- Both exes in the same directory, alternating, 5 rounds, pinned to the P-cores.
- Median of the run medians in ms. p is an exact two-sided permutation test on the run medians (the smallest possible p with 5 + 5 runs is 0.008).

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `json_deserialize_hot` | 1069.24 | 1077.52 | 1.008 | 0.873 | 1189.41 | 1204.07 | 1.012 | 0.016 |
| `reflection_invoke_hot` | 1665.53 | 1657.12 | 0.995 | 0.286 | 1972.70 | 1932.21 | 0.979 | 0.008 |
| `reflection_lookup_hot` | 867.99 | 801.82 | 0.924 | 0.008 | 1230.61 | 1210.38 | 0.984 | 0.016 |

- **No regression of 3 % or more.**
  - `json_deserialize_hot` is new (MYT-559). It deserializes a `Team` of 40 `Person` objects (private and protected inherited fields, a nested `Address`, an `int[]`, a value class) 4000 times, then a single `Address` 250,000 times.
  - It reads +0.8 % with the JIT (not significant) and +1.2 % with `--no-jit` (p 0.016). That is within the code-placement noise: the two reflection rows run no changed code and moved −0.5 % to −7.6 %.
- **A first design was slower and was dropped.**
  - A per-call field table (`MemberLookup::instanceFields`, a vector of hits built per class per call) made the one-small-object-per-call phase 17 % slower with the JIT and 23 % slower with `--no-jit`.
  - The allocation-free visitor that landed (`MemberLookup::forEachInstanceField`) measured equal or faster than the old parent walk in both phases and both tiers, before the final A/B above.
- **New, MYT-560:** `reflection_handle_{direct,invoke,bound,lambda}_hot`. The numbers and the decision are in `docs/spikes/MYT-560-method-handles.md`. Spike medians, JIT / `--no-jit`:
  - direct: 557.9 / 1228.1
  - invoke: 1602.9 / 1928.6
  - bound: 1699.8 / 2818.0
  - lambda: 961.3 / 1623.5

### MYT-659: Method.invoke without its wrapper frame (2026-12-19, branch MYT-659-560-562)

A/B of the control (the Release build at HEAD `01194ba2`, run from a `git archive` export with HEAD's `lib`) against the candidate (the branch's scratch build, run from the working tree with the new `lib`). Both exes in `bin\`, alternating, 5 rounds, pinned to the P-cores. Median of the run medians in ms; p is an exact two-sided permutation test on the run medians (the smallest possible p with 5 + 5 runs is 0.008).

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `reflection_handle_invoke_hot` | 1797.20 | 950.73 | 0.529 | 0.008 | 2011.57 | 1229.80 | 0.611 | 0.008 |
| `reflection_invoke_hot` | 1840.01 | 977.91 | 0.531 | 0.008 | 1952.19 | 1200.46 | 0.615 | 0.008 |
| `reflection_static_invoke_hot` | 2739.92 | 1159.16 | 0.423 | 0.008 | 3336.95 | 1876.25 | 0.562 | 0.008 |
| `reflection_field_getset_hot` | 1352.40 | 428.78 | 0.317 | 0.008 | 1866.11 | 852.93 | 0.457 | 0.008 |
| `reflection_newinstance_hot` | 1251.31 | 746.18 | 0.596 | 0.008 | 1708.70 | 1206.33 | 0.706 | 0.008 |
| `reflection_handle_bound_hot` | 1905.55 | 1673.80 | 0.878 | 0.008 | 2824.11 | 2098.55 | 0.743 | 0.008 |
| `reflection_getclass_hot` | 101.60 | 83.37 | 0.821 | 0.008 | 247.52 | 225.37 | 0.911 | 0.008 |
| `reflection_array_getset_hot` | 1155.36 | 1084.47 | 0.939 | 0.008 | 1014.24 | 935.91 | 0.923 | 0.008 |
| `reflection_discovery_scan` | 1400.90 | 1316.96 | 0.940 | 0.008 | 1940.77 | 1833.29 | 0.945 | 0.008 |
| `reflection_lookup_hot` | 853.38 | 797.13 | 0.934 | 0.008 | 1238.11 | 1202.58 | 0.971 | 0.008 |
| `reflection_handle_direct_hot` | 583.31 | 551.45 | 0.945 | 0.008 | 1228.35 | 1232.99 | 1.004 | 0.302 |
| `reflection_handle_lambda_hot` | 968.76 | 969.00 | 1.000 | 0.921 | 1642.23 | 1637.25 | 0.997 | 0.984 |

- **Where the gain comes from.**
  - `Method.invoke`, `Constructor.newInstance`, `Field.get` and `Field.set` compile to their natives on a receiver typed by their class: the `.mt` wrapper frame is gone.
  - JIT code caches a native callee per call site (`jit_call_function_ic`). Measured alone, step against step, it gave 0.920 on `reflection_handle_invoke_hot`, 0.841 on `reflection_getclass_hot`, 0.894 on `reflection_field_getset_hot` and 0.889 on `reflection_static_invoke_hot` (JIT, p 0.008).
  - The interpreter no longer copies a native's name on every call, and a reflective call no longer copies its target.
- **The ticket's gate is met:** `reflection_handle_invoke_hot` is 47 % faster with the JIT and 39 % faster with `--no-jit` (at least 30 % was required). With the JIT it now runs level with the lambda ceiling (950.7 vs 969.0 ms).
- **No regression of 3 % or more.**
  - A one-round screen of all 93 benchmarks in both tiers flagged eight rows at +3 % or more. Rechecked with 5 rounds, seven were under 3 % (`collections_hash_user_class_hot` +0.6 %, `map_iteration_hot` +0.6 %, `map_linkedhashmap_int_hot` +1.0 %, `megamorphic_dispatch` +1.6 %, `value_class_array_field_write` +1.8 %, `list_iface_iteration_hot --no-jit` +0.4 %, `for_each_loop` −3.1 %). The +65 % of `collections_hash_user_class_hot` in the screen was one bad run: three repeats of each exe all read about 340 ms.
  - `field_compare_hot` (JIT) read +4.8 % (p 0.008) against the Release control. Against a control built from HEAD the same way as the candidate (`build.bat --src` of a `git archive` export, same translation units, same link), it reads +2.9 % (p 0.008). Its hot loop is an OSR-compiled top-level loop of field compares that runs no changed code (the one changed instruction is the `print` after it). Step against step, the JIT call-site cache moved it +1.9 % (p 0.024), with identical JIT statistics. That is within the code-placement noise noted on 2026-12-04 for tight loops.
- **New, MYT-562:** the `lib/reflect` import costs about 15 ms per process start (13 ms inside `--benchmark`). The probes and numbers are in `docs/spikes/MYT-562-import-free-reflection.md`. They correct the MYT-560 note that each figure included about 350 ms of startup.

### MYT-681: async calls that do not hold up their caller (2027-01-01, branch MYT-681)

A/B of a scratch build of `da2bfbf5` (before the epic) against a scratch build of the branch (`8db7971c8`), same flags, each run from its own tree. Alternating, 7 rounds, pinned to the P-cores, **a new copy of both exes in every round**. Median over the copies of the best time in ms; p is a Mann-Whitney test (normal approximation) on the 7 copies. These 19 scripts were chosen: the async ones, some that stand for calls, objects and streams, and those that read more than 5 % slower in a first run over all scripts.

**The noise rule:** the small loops move by 8 to 10 % from the placement of the code alone. A difference below that counts only when it shows in several builds or has a known cause.

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `async_await_tight_loop` | 270.7 | 235.6 | 0.870 | 0.021 | 649.2 | 609.8 | 0.939 | 0.021 |
| `async_await_settled_callee_hot` | 810.5 | 715.6 | 0.883 | 0.021 | 1651.2 | 1559.1 | 0.944 | 0.021 |
| `async_await_chain` | 514.9 | 458.5 | 0.890 | 0.030 | 1024.1 | 956.3 | 0.934 | 0.021 |
| `async_await_fanout` | 344.7 | 940.9 | 2.730 | 0.002 | 921.0 | 1177.6 | 1.279 | 0.002 |
| `object_alloc` | 312.5 | 293.9 | 0.941 | 0.021 | 1092.5 | 1074.0 | 0.983 | 0.523 |
| `linked_list_nested_hot` | 81.8 | 80.8 | 0.988 | 0.201 | 262.2 | 264.2 | 1.008 | 0.443 |
| `object_array_field_hot` | 97.4 | 96.5 | 0.991 | 0.160 | 680.6 | 721.2 | 1.060 | 0.160 |
| `static_call_hot` | 150.4 | 149.6 | 0.994 | 0.609 | 1911.9 | 1902.5 | 0.995 | 0.701 |
| `lambda_call_hot` | 455.1 | 456.4 | 1.003 | 0.898 | 851.9 | 864.7 | 1.015 | 0.097 |
| `method_dispatch` | 63.1 | 63.5 | 1.005 | 1.000 | 1053.4 | 1060.5 | 1.007 | 0.798 |
| `switch_dispatch_hot` | 147.4 | 149.7 | 1.015 | 0.250 | 2136.1 | 2085.1 | 0.976 | 0.015 |
| `stream_pipeline_hot` | 131.8 | 136.3 | 1.034 | 0.097 | 282.0 | 284.6 | 1.009 | 0.307 |
| `value_receiver_argument_hot` | 234.9 | 250.4 | 1.066 | 0.021 | 783.3 | 802.0 | 1.024 | 0.021 |
| `collections_hash_user_class_hot` | 296.8 | 321.4 | 1.083 | 0.125 | 665.2 | 664.7 | 0.999 | 0.898 |
| `try_catch_finally_hot` | 107.2 | 116.6 | 1.088 | 0.030 | 487.9 | 475.1 | 0.974 | 0.021 |
| `reflection_newinstance_hot` | 628.0 | 686.1 | 1.092 | 0.097 | 1014.1 | 1069.9 | 1.055 | 0.021 |
| `function_call_medium_hot` | 101.5 | 113.2 | 1.115 | 0.003 | 1601.0 | 1517.6 | 0.948 | 0.021 |
| `box_unbox_hot` | 598.6 | 690.9 | 1.154 | 0.021 | 2457.6 | 2478.7 | 1.009 | 0.371 |
| `gc_cycle_churn` | 159.0 | 262.1 | 1.648 | 0.002 | 423.4 | 433.9 | 1.025 | 0.250 |

The benchmarks of the awaits, with the instructions of one run (`--benchmark` reports them; with the JIT, those that the interpreter ran):

| Benchmark | What waits | Instructions, JIT ctl | JIT new | `--no-jit` ctl | `--no-jit` new |
| --- | --- | ---: | ---: | ---: | ---: |
| `async_await_tight_loop` | nothing | 12,422 | 12,422 | 32,000,032 | 32,000,032 |
| `async_await_chain` | nothing | 23,322 | 23,322 | 34,500,032 | 34,500,032 |
| `async_await_settled_callee_hot` (new) | nothing, the `await` is in a compiled callee | 14,922 | 14,922 | 62,000,032 | 62,000,032 |
| `async_await_fanout` (new) | 800 rounds of 1,000 calls for one promise | 89,392 | 7,252,482 | 46,450,433 | 46,450,433 |
| `async_await_pending_chain` (new) | one call, 1,000,000 times | 125,022 | 12,006,522 | 125,022 | 25,000,032 |

- **An `await` of a settled promise goes on at once, and costs less than before:** 11 to 13 % less with the JIT, 6 to 7 % less with `--no-jit`. The instructions are the same, so the code does the same work. These three are the guard for the decision that a settled `await` does not yield.
- **`async_await_pending_chain` has no ratio.** The control gives up after 5,000 waits (the cap of 10,000 ticks) and ends with exit code 0 and without its result. New, 4 rounds with one file: 852 ms with the JIT and 682 ms with `--no-jit` for a million waits, 0.7 to 0.9 µs for one. The control needs 12 ms for its 5,000, 2.4 µs for one. The JIT is slower here because the loop leaves compiled code at every wait and enters it again.
- **`async_await_fanout` does different work.** In the control `open()` waited in place, so its promise was settled when the calls asked for it, and none of the 800,000 waited. Now all of them wait, a thousand at a time, which is what the epic is for. That costs about 0.7 µs for a call with the JIT and 0.3 µs with `--no-jit`.
- **Objects made in compiled code cost about 45 ns more**, and that is real: `box_unbox_hot`, `reflection_newinstance_hot`, `collections_hash_user_class_hot` and probably `value_receiver_argument_hot`. In a series of builds of the branch the step is at one change: the collector is told of these objects (MYT-746). Without it, a hot loop that makes objects which refer to each other never gives their memory back. MYT-464 is the ticket for a cheaper registration.
- **`gc_cycle_churn` is slower because it frees its garbage.** With the JIT the control kept every pair: 143 MB at the peak, now 11 MB. With `--no-jit` both free it, and the times are level.
- **`function_call_medium_hot` and `try_catch_finally_hot` read as placement, not as a change.** Over 22 builds of the branch the first reads 103 to 105 ms in 16 of them, at the start as well as near the end, and 106 to 119 in the others. The second varies between 105 and 119 ms without a step that belongs to a change.
- **All benchmarks, two rounds with one file per build:** the median of the ratios over 99 scripts is 1.004 with the JIT and 1.008 with `--no-jit`. A script of one line takes 10.5 ms in both.

### MYT-747 to MYT-757: compiled try statements and lambdas, calls by name (2026-12-30, branch fix-bugs)

A/B of a scratch build of `c035b900` against a scratch build of the branch (`79fffab7b`), same flags, each run from its own tree. Alternating, 7 rounds, pinned to the P-cores; a run is repeated when the rest of the machine was busy. **Every round runs a new copy of both exes** (see the first point below). Median over the copies of the best time in ms; p is a Mann-Whitney test (normal approximation) on the 7 copies. These 24 of the 96 benchmarks were picked from one round of all of them, because they had moved most or belong to a changed path.

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `try_catch_finally_hot` | 331.5 | 109.7 | 0.331 | 0.002 | 476.4 | 481.5 | 1.011 | 0.097 |
| `string_ops` | 76.4 | 34.8 | 0.455 | 0.002 | 249.6 | 216.6 | 0.868 | 0.002 |
| `overload_dispatch_hot` | 438.7 | 202.1 | 0.461 | 0.002 | 3150.2 | 1883.8 | 0.598 | 0.002 |
| `string_interpolation_hot` | 123.0 | 62.5 | 0.508 | 0.002 | 200.0 | 140.2 | 0.701 | 0.002 |
| `switch_dispatch_hot` | 256.1 | 139.8 | 0.546 | 0.002 | 2048.3 | 2119.0 | 1.035 | 0.002 |
| `string_build_call_hot` | 64.8 | 35.5 | 0.549 | 0.002 | 116.6 | 83.8 | 0.719 | 0.002 |
| `pattern_match_hot` | 244.2 | 136.6 | 0.559 | 0.002 | 1649.2 | 1680.6 | 1.019 | 0.002 |
| `stream_collect_hot` | 281.2 | 178.2 | 0.634 | 0.002 | 736.2 | 652.7 | 0.887 | 0.002 |
| `function_call_medium_hot` | 153.5 | 99.1 | 0.646 | 0.002 | 1523.2 | 1589.9 | 1.044 | 0.002 |
| `reflection_lookup_hot` | 414.1 | 270.2 | 0.653 | 0.002 | 1098.2 | 752.8 | 0.686 | 0.002 |
| `object_native_methods_hot` | 454.3 | 303.8 | 0.669 | 0.002 | 586.0 | 429.8 | 0.734 | 0.002 |
| `object_native_methods_filler_hot` | 467.4 | 316.2 | 0.676 | 0.002 | 595.5 | 438.6 | 0.737 | 0.002 |
| `stream_pipeline_hot` | 189.8 | 131.0 | 0.690 | 0.002 | 332.7 | 279.1 | 0.839 | 0.002 |
| `stream_distinct_hot` | 148.2 | 111.3 | 0.751 | 0.002 | 354.7 | 313.3 | 0.883 | 0.002 |
| `reflection_discovery_scan` | 627.2 | 473.1 | 0.754 | 0.002 | 1735.3 | 1372.8 | 0.791 | 0.002 |
| `generic_instance_dispatch_hot` | 300.4 | 231.5 | 0.771 | 0.002 | 842.5 | 673.3 | 0.799 | 0.002 |
| `ic_transition_hot` | 113.2 | 89.5 | 0.791 | 0.002 | 795.7 | 627.2 | 0.788 | 0.002 |
| `recursive` | 590.1 | 527.6 | 0.894 | 0.002 | 2048.0 | 1932.4 | 0.944 | 0.002 |
| `queue_linkedlist_hot` | 890.1 | 806.3 | 0.906 | 0.030 | 2787.3 | 2427.5 | 0.871 | 0.002 |
| `collection_foreach_lambda_hot` | 530.9 | 491.5 | 0.926 | 0.002 | 1668.8 | 1383.7 | 0.829 | 0.002 |
| `reflection_invoke_hot` | 714.7 | 686.8 | 0.961 | 0.002 | 946.8 | 950.4 | 1.004 | 0.443 |
| `collections_hash_hot` | 242.9 | 234.3 | 0.964 | 0.002 | 516.5 | 523.0 | 1.013 | 0.048 |
| `method_dispatch` | 61.4 | 60.2 | 0.981 | 0.007 | 1272.2 | 1004.9 | 0.790 | 0.002 |
| `switch_on_string_hot` | 284.6 | 282.5 | 0.992 | 0.003 | 461.9 | 468.0 | 1.013 | 0.011 |

- **An exe has a place of its own.** Windows chooses the load address once per file, so all rounds with one file repeat the same luck. A byte-identical copy ran `boxed_bool_dispatch_hot` in 268 ms instead of 328 ms, and every build runs `bitwise_tight_loop` with the JIT in either 51 or 70 ms. Copy both exes for each round before a difference in a small loop is believed; for a row below 5 %, compare several function orders of the linker (`/ORDER`) as well.
- **All benchmarks, one round.** With one file per build and another program compiling at the same time, the geometric mean of the ratios was 0.89 with the JIT and 0.90 without. 22 scripts read more than 3 % slower there. Thirteen of them were measured apart, with 12 function orders of both builds: the rows without the JIT are level or faster (0.970 to 0.999), and so are `array_literal_alloc_hot` and `bitwise_tight_loop`. The other nine read 0.74 to 1.04 in two quiet rounds.
- **Slower with the JIT, and real:** `boxed_bool_dispatch_hot` 1.017 (p < 0.001) and `array_multi_alloc` 1.022 (p 0.005), 24 rounds. Read from the code, not isolated: a constructor may throw into a handler of the same function and its arguments are in operand slots (MYT-754), and the array helper catches errors of the allocation. `object_alloc_nested` 1.010 (p 0.059) and `field_compare_hot` 1.013 (p 0.24) are not told from noise; `object_alloc`, `gc_churn_intense_hot` and `null_narrowing_while_hot` are level.
- **Slower with `--no-jit` in the table:** `function_call_medium_hot`, `switch_dispatch_hot` and `pattern_match_hot` by 2 to 4 %. One function order per build, so placement is not ruled out.
- **Faster because more is compiled (MYT-754):** functions with `try`, functions that create lambdas or call a native of a host, and texts whose literals are joined when they are compiled.
- **Faster because a call names its method (MYT-750):** the overload is chosen by the compiler, and the run time finds the method without the text of its name.
- **`function_call_medium_hot`:** 106.8 to 99.2 ms by the last commit alone (24 rounds, 12 function orders): a call empties its argument slots in place, not through a temporary that is written in two parts and read as one.

### MYT-737 to MYT-745: compiled calls, collections and reflective field access (2026-12-24, branch fix-bugs)

A/B of a scratch build of `73c6f95e` against a scratch build of the branch, same flags, each run from its own tree. Alternating, 7 rounds, pinned to the P-cores, idle machine. Median of the run medians in ms; p is an exact two-sided permutation test on the run medians. Only these 17 benchmarks were run, not the whole suite.

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `lambda_call_hot` | 537.36 | 502.19 | 0.935 | 0.001 | 989.25 | 944.93 | 0.955 | 0.002 |
| `map_hashmap_int_hot` | 413.32 | 343.18 | 0.830 | 0.001 | 661.52 | 614.97 | 0.930 | 0.001 |
| `map_linkedhashmap_int_hot` | 1369.99 | 779.85 | 0.569 | 0.001 | 2906.30 | 2628.62 | 0.904 | 0.001 |
| `ic_transition_hot` | 324.54 | 115.25 | 0.355 | 0.001 | 832.19 | 819.95 | 0.985 | 0.079 |
| `queue_arrayqueue_hot` | 678.42 | 314.06 | 0.463 | 0.001 | 1563.16 | 1393.81 | 0.892 | 0.001 |
| `queue_linkedlist_hot` | 1892.58 | 905.87 | 0.479 | 0.001 | 3928.95 | 2922.40 | 0.744 | 0.001 |
| `reflection_handle_direct_hot` | 570.81 | 193.75 | 0.339 | 0.001 | 1131.49 | 1006.96 | 0.890 | 0.001 |
| `interface_dispatch_collections_hot` | 301.69 | 161.93 | 0.537 | 0.001 | 1489.33 | 1406.78 | 0.945 | 0.001 |
| `reflection_field_getset_hot` | 467.33 | 347.68 | 0.744 | 0.001 | 880.36 | 729.90 | 0.829 | 0.001 |
| `map_iteration_hot` | 1026.06 | 416.31 | 0.406 | 0.001 | 1306.43 | 977.06 | 0.748 | 0.001 |
| `overload_dispatch_hot` | 518.29 | 452.48 | 0.873 | 0.001 | 3270.13 | 3313.07 | 1.013 | 0.061 |
| `reflection_static_invoke_hot` | 1427.47 | 1321.02 | 0.925 | 0.224 | 2300.76 | 2273.58 | 0.988 | 0.432 |
| `switch_on_string_hot` | 329.74 | 295.48 | 0.896 | 0.001 | 513.86 | 484.30 | 0.942 | 0.001 |
| `async_await_tight_loop` | 570.82 | 294.33 | 0.516 | 0.001 | 697.03 | 682.42 | 0.979 | 0.386 |
| `method_dispatch` | 88.99 | 62.43 | 0.702 | 0.001 | 1343.91 | 1319.12 | 0.982 | 0.010 |
| `recursive` | 662.01 | 609.73 | 0.921 | 0.001 | 2250.00 | 2136.83 | 0.950 | 0.001 |
| `try_catch_finally_hot` | 361.79 | 339.79 | 0.939 | 0.001 | 513.07 | 492.59 | 0.960 | 0.001 |

- **Won back.** The first nine rows are the ones that MYT-661 to MYT-732 had made slower. With both ratios multiplied, each of them is now below the state before that work (`lambda_call_hot`, the closest: 1.032 × 0.935 = 0.965).
- **Found and fixed here.** `try_catch_finally_hot` first read +11 % with the JIT and +8 % without, in five link orders of both builds: the way through a `finally` block ran 8 more instructions than before. The common exit is asked for before the exception now, and the slots are cleared only for a block with a loop. That row was measured again after the fix (2026-12-25).
- **The largest part was old.** Every compiled frame with boxed values prepared and cleaned 256 operand slots and 96 slots for the locals of inlined calls, whatever the function used. A frame now has the slots its code uses.
- **Added by MYT-661 to MYT-732 and taken back:** the error text of `Field.set`, the test before a lambda call, and the lookup of the inline cache on every use (its address is in the code now).
- **Older, on the same paths:** the entry of a hash map holds its key once (MYT-570 had added fields to it), a direct method call no longer looks its frame name up, and the test whether a `Value` is reference counted has no jump.
- **Interpreter:** a field access inside its own class builds no access context.
- **Kept:** the access checks, compiled code per program, the `iterator()` test and the release of long chains without recursion. Each guards a fixed bug.

### MYT-661 to MYT-732: correctness fixes across the engine (2026-12-23, branch fix-bugs)

A/B of a scratch build of the commit before this work against a scratch build of the branch (`e6087e89`), same flags, each run from its own tree (the old standard library does not compile with the new type checks). Alternating, 5 rounds, pinned to the P-cores, idle machine. Median of the run medians in ms, JIT on; p is an exact two-sided permutation test on the run medians.

| Benchmark | ctl | new | ratio | p |
| --- | ---: | ---: | ---: | ---: |
| `polymorphic_field_hot` | 103.40 | 66.97 | 0.648 | 0.008 |
| `inline_value_object_hot` | 174.60 | 129.82 | 0.744 | 0.008 |
| `object_array_field_hot` | 209.16 | 158.78 | 0.759 | 0.008 |
| `string_ops` | 109.78 | 85.39 | 0.778 | 0.008 |
| `exception_throw_hot` | 751.40 | 621.06 | 0.827 | 0.008 |
| `json_deserialize_hot` | 1077.14 | 959.37 | 0.891 | 0.008 |
| `object_native_methods_hot` | 520.77 | 511.99 | 0.983 | 0.008 |
| `cast_hot` | 325.54 | 323.52 | 0.994 | 0.016 |
| `lambda_call_hot` | 535.22 | 552.45 | 1.032 | 0.008 |
| `map_hashmap_int_hot` | 398.13 | 413.64 | 1.039 | 0.016 |
| `map_linkedhashmap_int_hot` | 1363.64 | 1416.44 | 1.039 | 0.008 |
| `ic_transition_hot` | 327.09 | 340.83 | 1.042 | 0.008 |
| `queue_arrayqueue_hot` | 690.68 | 721.35 | 1.044 | 0.008 |
| `queue_linkedlist_hot` | 1896.42 | 2016.53 | 1.063 | 0.008 |
| `reflection_handle_direct_hot` | 574.98 | 614.30 | 1.068 | 0.008 |
| `interface_dispatch_collections_hot` | 292.76 | 316.36 | 1.081 | 0.048 |
| `reflection_field_getset_hot` | 427.31 | 467.96 | 1.095 | 0.008 |

- **Interpreter.** All 94 benchmarks with `--no-jit`, 3 rounds, on the build before the last fix: most are 2 to 14 % faster, none more than 4 % slower (`value_class_array_field_write` +3.9 %, `polymorphic_field_hot` +2.1 %).
- **JIT, slower rows.** The nine rows above 1.03 are real at 5 rounds. Measured apart in MYT-745, by sampling: the error text `Field.set` built for every call, the test for Object's methods before every lambda call, larger entries in the hash maps, and the longer key of the inline cache table since compiled code is kept per program. The nine rows are won back in MYT-745, see that section.
- **Found and fixed here.** `object_native_methods_hot` read +11 %: the access check looked the method up a second time on every inline cache miss, and Object's native methods always miss. With one lookup it is level.

### MYT-655: object arrays without by-field storage (2026-12-22, branch MYT-499-655-658)

A/B of a scratch build of HEAD (`09f7e623`) against a scratch build of the branch, same flags, both from the HEAD export. Alternating, 5 rounds, pinned to the P-cores. Median of the run medians in ms; p is an exact two-sided permutation test on the run medians.

| Benchmark | JIT ctl | JIT new | ratio | p | `--no-jit` ctl | `--no-jit` new | ratio | p |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `object_array_field_hot` | 250.41 | 248.98 | 0.994 | 0.595 | 765.28 | 759.53 | 0.992 | 0.651 |
| `value_class_array_field_write` | 178.02 | 171.53 | 0.964 | 0.008 | 529.86 | 521.44 | 0.984 | 0.008 |
| `value_class_mut_hot` | 728.29 | 728.46 | 1.000 | 0.857 | 2718.98 | 2682.54 | 0.987 | 0.071 |
| `array_literal_alloc_hot` | 112.32 | 103.16 | 0.918 | 0.008 | 388.01 | 390.80 | 1.007 | 0.643 |
| `array_multi_alloc` | 35.73 | 34.49 | 0.965 | 0.008 | 85.97 | 84.58 | 0.984 | 0.016 |
| `array_multi_get` | 1113.38 | 1113.30 | 1.000 | 0.714 | 2236.64 | 2255.13 | 1.008 | 0.500 |
| `reflection_array_getset_hot` | 1222.41 | 1218.62 | 0.997 | 0.952 | 1007.86 | 991.33 | 0.984 | 0.198 |
| `queue_arrayqueue_hot` | 743.19 | 748.11 | 1.007 | 0.532 | 1860.78 | 1853.13 | 0.996 | 0.611 |
| `queue_arraydeque_hot` | 776.23 | 768.78 | 0.990 | 0.762 | 1726.66 | 1750.71 | 1.014 | 0.556 |
| `list_sort_hot` | 224.30 | 234.15 | 1.044 | 0.849 | 410.23 | 399.45 | 0.974 | 0.802 |
| `list_sort_sorted_probe` | 118.58 | 117.06 | 0.987 | 0.603 | 193.59 | 194.03 | 1.002 | 0.635 |
| `method_dispatch` | 99.54 | 96.95 | 0.974 | 0.198 | 1444.88 | 1493.96 | 1.034 | 0.786 |
| `megamorphic_dispatch` | 100.28 | 99.82 | 0.995 | 0.802 | 1399.16 | 1372.11 | 0.981 | 0.397 |
| `primitive_method_dispatch` | 156.38 | 153.39 | 0.981 | 0.849 | 536.47 | 559.60 | 1.043 | 0.706 |

- **New: `object_array_field_hot`.** 64 objects in one array: element field reads and writes, and element reads. It covers the path that used the by-field storage; removing that storage left it level in both tiers.
- **No significant slowdown.** The rows above 1.03 (`list_sort_hot` with the JIT, `method_dispatch` and `primitive_method_dispatch` with `--no-jit`) have p between 0.7 and 0.85, so they are noise at 5 rounds.

### MYT-650: native Object methods without a scan (2026-12-19, branch MYT-649-650-652)

A/B of a control built from HEAD `626dd3fc` (a `git archive` export compiled with the Release flags of every translation unit, same link) against the candidate built the same way from the working tree, which also holds MYT-649 and MYT-652. Alternating, 3 rounds of `--benchmark=<file> --benchmark-iterations=5`, pinned to the P-cores, no build running. Median of the run medians in ms (`collections_hash_user_class_hot` with the JIT: 9 rounds).

| Benchmark | JIT ctl | JIT new | ratio | `--no-jit` ctl | `--no-jit` new | ratio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `object_native_methods_hot` | 1258.10 | 488.76 | 0.388 | 1405.24 | 636.49 | 0.453 |
| `object_native_methods_filler_hot` | 2225.72 | 503.19 | 0.226 | 2359.31 | 646.26 | 0.274 |
| `reflection_getclass_hot` | 84.02 | 81.47 | 0.970 | 232.21 | 233.23 | 1.004 |
| `collections_hash_user_class_hot` | 338.51 | 341.54 | 1.009 | 752.52 | 757.13 | 1.006 |
| `map_hashmap_int_hot` | 390.71 | 391.63 | 1.002 | 648.40 | 647.32 | 0.998 |
| `object_alloc` | 322.76 | 318.96 | 0.988 | 1426.13 | 1419.98 | 0.996 |

- **Cause.** A call of `hashCode`, `toString` or `equals` on a class that declares none misses the exact bytecode lookup, and `MethodResolver`'s prefix fallback then scanned every function of the program and of each loaded program, on every call (the interpreter's IC path resolves twice). The new per-program index (`BytecodeProgram::findFunctionByMethodKey`) answered the fallback with one hash lookup per program and picked the function the scan picked. Since MYT-750 neither is there any more: a method's code is found by its full name only, and `Object`'s own methods are native.
- **The cost no longer grows with the program.** `object_native_methods_filler_hot` is `object_native_methods_hot` plus a class of 300 one-line methods. The filler made the loop 1.77× as slow with the JIT and 1.68× with `--no-jit` on the control; on the candidate 1.03× and 1.02× (about 14 ms, the compile of the 300 methods, is in the wall time). Run ranges do not overlap (e.g. JIT, filler: control 2187–2227, candidate 497–504).
- **`reflection_getclass_hot`** no longer takes this path (MYT-547 compiles `getClass()` to `__reflect_getClassMirror`): −3.0 % with the JIT, +0.4 % with `--no-jit`, within noise. The ticket's 14 % regression was measured before MYT-547.
- **Sentinels** (`collections_hash_user_class_hot`, `map_hashmap_int_hot`, `object_alloc`) move under 1 %. The 3-round JIT median of `collections_hash_user_class_hot` read +3.3 % with one slow control run; 9 rounds read +0.9 %.

### `list_sort_hot`: sorted and reversed input

`SortUtils::quicksort` (`mType/tests/testFiles/lib/utils/SortUtils.mt:24-49`)
is a recursive last-pivot Lomuto sort. On already-sorted or reversed input it
recurses n + ~5 frames deep. The VM call-depth limit is 10000
(`mType/constants/ExecutionMode.hpp:36`).

- **Canonical size:** DEEP_N = 300 × 4 rounds for each of the sorted and
  reversed phases. Both tiers print `list_sort_hot random=13307640805645
  sorted=251997200 reversed=252539000`, which matches `.expected`. Neither
  tier overflows the stack.
- **Why 300 and not 1000:** with the JIT on, per-call cost grows with
  recursion depth (MYT-618). The ladder below holds the work fixed
  (n² × rounds ≈ 1M) and varies the depth. It runs only the already-sorted
  phase, with the random and reversed phases removed, and shows process wall
  time in ms for one run of the 15ee8843 build.

  | Sorted-input depth (n × rounds) | JIT on | `--no-jit` |
  | --- | ---: | ---: |
  | 200 × 25 | 1689 | 707 |
  | 240 × 17 | 1864 | 675 |
  | 300 × 11 | 2132 | 687 |
  | 500 × 4 | 3007 | 697 |
  | 1000 × 1 | 5509 | 676 |

  Each phase on its own, at DEEP_N = 1000 × 1 round:

  | Phase | JIT on | `--no-jit` |
  | --- | ---: | ---: |
  | random (depth about 25) | 442 | 386 |
  | sorted | 5509 | 676 |
  | reversed | 4835 | 535 |

  At that size the whole benchmark took 10.1 s with the JIT on and 1.45 s
  with `--no-jit`. Output was identical and neither tier overflowed.
- **Over the depth limit:** `list_sort_sorted_probe.mt` sorts an already-sorted
  list of n = 11000 once. It is not in the suite; see `docs/benchmarks.md`.
  It ran on the 15ee8843 build, and c32b5cad changes no VM or library code.
  Results:

  ```text
  --no-jit: exit 1 after 77.6 s, stderr:
  error[MT-E5005]: Stack overflow: Maximum call stack depth of 10000 exceeded.
  This may indicate infinite recursion.
  Call stack trace (most recent call first):
    [9990] SortUtils::quicksortRange/T[],int,int,Comparator<T>$static
    [9991] SortUtils::quicksortRange/T[],int,int,Comparator<T>$static
    [9992] SortUtils::quicksortRange/T[],int,int,Comparator<T>$static
    [9993] SortUtils::quicksortRange/T[],int,int,Comparator<T>$static
    [9994] SortUtils::quicksortRange/T[],int,int,Comparator<T>$static
    [9995] SortUtils::quicksortRange/T[],int,int,Comparator<T>$static
    [9996] SortUtils::quicksortRange/T[],int,int,Comparator<T>$static
    [9997] SortUtils::quicksortRange/T[],int,int,Comparator<T>$static
    [9998] SortUtils::quicksortRange/T[],int,int,Comparator<T>$static
    [9999] SortUtils::partition/T[],int,int,Comparator<T>$static
    [10000] __lambda_0 <- stack overflow here

  JIT on: did not finish. The process was still running when a 3600 s
  timeout killed it. Stdout held only the "Execution Mode: Bytecode VM + JIT"
  banner; stderr was empty.
  ```

  The overflow is a runtime error, and mType `catch` cannot catch it.

  Why the JIT run did not finish:
  - **The fit.** From the ladder above, each comparison in the sorted phase
    costs about 1.3 µs plus about 29 ns per frame of recursion depth with the
    JIT on. With `--no-jit` it stays flat at about 1.3 µs.
  - **What it predicts.** Reaching depth 10000 at n = 11000 takes about
    6 × 10⁷ comparisons. That is about 78 s with `--no-jit`, against 77.6 s
    observed. With the JIT on it is about 1 h 45 min, so the 3600 s timeout
    is expected even without a hang.
  - **What was not observed.** Whether the JIT run would then overflow like
    `--no-jit`, crash or hang.

  The probe result is also recorded on MYT-618.

### Notable movements vs prior 2026-06-02 (MYT-373) baseline

These are JIT-on medians. 108 commits separate the two runs, and MYT-568 changes
no runtime code, so none of these movements comes from this branch.

Regressions (median delta ≥ +10%):

| Benchmark | Prior | New | Δ |
| --- | ---: | ---: | ---: |
| `array_multi_get.mt` | 279.03 | 1119.47 | **+301.2%** |
| `cast_hot.mt` | 276.05 | 448.18 | **+62.4%** |
| `string_interpolation_hot.mt` | 216.45 | 342.51 | **+58.2%** |
| `reflection_lookup_hot.mt` | 1491.39 | 2206.56 | **+48.0%** |
| `overload_dispatch_hot.mt` | 509.72 | 660.50 | **+29.6%** |
| `cast_miss_hot.mt` | 201.50 | 245.39 | **+21.8%** |
| `for_each_loop.mt` | 121.05 | 144.15 | **+19.1%** |
| `substring_hot.mt` | 84.16 | 97.05 | **+15.3%** |
| `abstract_dispatch_hot.mt` | 108.44 | 123.55 | **+13.9%** |
| `stream_pipeline_hot.mt` | 396.94 | 445.77 | **+12.3%** |
| `collections_hashset_hot.mt` | 161.82 | 180.48 | **+11.5%** |

Improvements (median delta ≤ −5%):

| Benchmark | Prior | New | Δ |
| --- | ---: | ---: | ---: |
| `polymorphic_field_hot.mt` | 533.95 | 116.25 | **−78.2%** |
| `switch_on_string_hot.mt` | 702.94 | 320.00 | **−54.5%** |
| `collections_hash_hot.mt` | 639.08 | 426.91 | **−33.2%** |
| `switch_dispatch_hot.mt` | 485.91 | 329.94 | **−32.1%** |
| `primitive_method_dispatch.mt` | 202.98 | 151.61 | **−25.3%** |
| `boxed_bool_dispatch_hot.mt` | 463.08 | 350.33 | **−24.3%** |
| `arithmetic_tight_loop.mt` | 105.39 | 83.03 | **−21.2%** |
| `box_unbox_hot.mt` | 904.15 | 719.62 | **−20.4%** |
| `collections_hash_user_class_hot.mt` | 644.93 | 520.53 | **−19.3%** |
| `field_read_hot.mt` | 83.41 | 70.26 | **−15.8%** |
| `async_await_tight_loop.mt` | 640.45 | 557.48 | **−13.0%** |
| `static_call_hot.mt` | 177.69 | 155.35 | **−12.6%** |
| `async_await_chain.mt` | 1271.87 | 1118.84 | **−12.0%** |
| `value_class_mut_hot.mt` | 502.21 | 445.67 | **−11.3%** |
| `generic_dispatch_hot.mt` | 686.69 | 628.53 | **−8.5%** |
| `field_write_hot.mt` | 83.29 | 77.27 | **−7.2%** |
| `megamorphic_dispatch.mt` | 107.90 | 101.44 | **−6.0%** |
| `lambda_call_hot.mt` | 703.72 | 662.63 | **−5.8%** |
| `try_catch_finally_hot.mt` | 379.49 | 357.40 | **−5.8%** |
| `inline_polymorphic.mt` | 105.91 | 100.56 | **−5.1%** |
| `method_chain_hot.mt` | 22.55 | 21.42 | **−5.0%** |

### Summary (jit=on)

```
  Script                             min(ms)    median(ms)    instructions     calls
  arithmetic_tight_loop.mt             82.57         83.03           20517         0
  method_dispatch.mt                  102.34        102.40           14027       500
  object_alloc.mt                     346.37        348.35           13512         0
  object_alloc_nested.mt              751.67        758.36           17012       500
  gc_cycle_churn.mt                   251.99        256.19           28013    160900
  field_write_hot.mt                   75.97         77.27            8019         1
  field_read_hot.mt                    67.63         70.26            9021         1
  polymorphic_field_hot.mt            115.39        116.25           10588         8
  string_ops.mt                       112.56        113.90           19019         0
  recursive.mt                        680.13        690.23           17261   2545487
  bitwise_tight_loop.mt                78.37         80.43           23019         0
  short_circuit_chain.mt               69.97         70.09           24909         0
  primitive_method_dispatch.mt        151.51        151.61           32040         0
  array_multi_alloc.mt                 36.23         36.70            9911       500
  array_multi_get.mt                 1115.08       1119.47           60117       500
  for_each_loop.mt                    139.65        144.15           54788      1007
  inline_monomorphic.mt                76.69         78.87           13014       500
  inline_branching.mt                  80.92         81.63           15015       500
  inline_polymorphic.mt               100.16        100.56           14033       500
  inline_polymorphic_mixed.mt         354.12        354.45           32908       500
  megamorphic_dispatch.mt             100.92        101.44           14041       500
  inline_value_object_hot.mt          173.83        174.94           12518       500
  function_call_hot.mt                 93.53         94.01           15011       500
  function_entry_tier_hot.mt           93.95         94.32           11812      1500
  function_call_medium_hot.mt         190.52        191.85           13911       500
  async_await_tight_loop.mt           556.14        557.48           12424       501
  async_await_chain.mt               1105.64       1118.84           23324      2001
  lambda_call_hot.mt                  662.39        662.63           12522   1999501
  lambda_closure_hot.mt               686.65        687.87           12527   1999502
  generic_dispatch_hot.mt             627.79        628.53           20076      1012
  try_catch_finally_hot.mt            356.98        357.40           50021      2000
  switch_dispatch_hot.mt              321.89        329.94           14736       500
  overload_dispatch_hot.mt            595.94        660.50           34026      2000
  abstract_dispatch_hot.mt            122.75        123.55           14029       500
  cast_hot.mt                         444.41        448.18           19550       500
  collections_hash_hot.mt             399.71        426.91           30265         2
  collections_hash_user_class_hot.mt        444.89        520.53           33276         2
  collections_hashset_hot.mt          179.07        180.48           18656         1
  stream_pipeline_hot.mt              407.45        445.77         2047494    252256
  reflection_lookup_hot.mt           1960.16       2206.56           81550   1203003
  pattern_match_hot.mt                404.84        439.97           12863       500
  string_interpolation_hot.mt         337.71        342.51         7400025         0
  boxed_primitive_dispatch_hot.mt        566.17        607.23           32804         0
  boxed_bool_dispatch_hot.mt          345.57        350.33           29278         0
  boxed_string_dispatch_hot.mt        372.34        374.64           24263         0
  box_unbox_hot.mt                    717.89        719.62           14513       500
  static_call_hot.mt                  155.03        155.35           32518      2000
  linked_list_nested_hot.mt           165.08        170.90          125010      1969
  method_chain_hot.mt                  21.40         21.42           36528      2389
  string_build_call_hot.mt             99.38        101.39           21015       500
  deep_inheritance_hot.mt              86.54         86.62           34516      3000
  interface_dispatch_collections_hot.mt        299.32        300.95           25970      1023
  cast_miss_hot.mt                    244.36        245.39           16447       500
  exception_throw_hot.mt              630.56        633.33         6450037    250001
  ic_transition_hot.mt                328.58        329.74           14175       505
  switch_on_string_hot.mt             317.08        320.00           17055       500
  substring_hot.mt                     97.02         97.05           13013         0
  gc_churn_intense_hot.mt             468.15        474.72           11812       500
  array_literal_alloc_hot.mt          109.14        109.72           29510         0
  value_class_mut_hot.mt              439.53        445.67           14517       500
  int_only_arith_hot.mt                39.83         40.09           14010         0
  field_compare_hot.mt                243.28        243.42           30982         0
  value_class_array_field_write.mt        178.41        180.40           19090       500
  null_narrowing_hot.mt               275.45        275.87           13475       600
  null_guard_clause_hot.mt            261.59        262.06           14225       600
  null_narrowing_while_hot.mt         380.71        380.88           32582      2030
  collection_foreach_lambda_hot.mt       1005.72       1023.09           88571   1003708
  list_sort_hot.mt                   1893.68       1909.45         2009968    668166
  stream_distinct_hot.mt              328.27        332.79          124366    202872
  map_iteration_hot.mt               1219.05       1228.49         9520615    579062
  stream_collect_hot.mt               328.00        328.26           71504     52682
  list_iface_iteration_hot.mt        1427.02       1431.59           73360      5004
```

### Summary (jit=off)

```
  Script                             min(ms)    median(ms)    instructions     calls
  arithmetic_tight_loop.mt           2125.59       2143.19       250000037         0
  method_dispatch.mt                 1486.34       1491.49        56000039   2000000
  object_alloc.mt                    1410.87       1416.25        54000022         0
  object_alloc_nested.mt             3719.10       3771.22       124000022   2000000
  gc_cycle_churn.mt                   583.05        605.37         8320023    360000
  field_write_hot.mt                  470.35        475.27        32000029         1
  field_read_hot.mt                   511.41        513.49        36000031         1
  polymorphic_field_hot.mt            506.99        509.10        42000098         8
  string_ops.mt                       293.89        295.20        21340039         0
  recursive.mt                       2246.46       2257.00       124024877  10410438
  bitwise_tight_loop.mt              4388.39       4401.42       460000029         0
  short_circuit_chain.mt             2763.05       2771.44       248932753         0
  primitive_method_dispatch.mt        487.71        491.23        32000060         0
  array_multi_alloc.mt                 76.62         76.94         2700021    100000
  array_multi_get.mt                 2171.16       2194.81       110911159      5000
  for_each_loop.mt                    572.93        574.51        42151400      3008
  inline_monomorphic.mt              1411.26       1427.76        52000024   2000000
  inline_branching.mt                1506.70       1512.41        60000025   2000000
  inline_polymorphic.mt              1461.68       1469.62        56000043   2000000
  inline_polymorphic_mixed.mt        2251.84       2254.46       131500043   2000000
  megamorphic_dispatch.mt            1481.89       1490.61        56000051   2000000
  inline_value_object_hot.mt         2155.49       2177.33        50000028   2000000
  function_call_hot.mt               1126.04       1126.29        84000021   2000000
  function_entry_tier_hot.mt         1373.47       1401.73        68000022   6000000
  function_call_medium_hot.mt        1784.02       1791.25       134000021   2000000
  async_await_tight_loop.mt           738.50        739.13        32000034   1000001
  async_await_chain.mt               1136.95       1144.13        34500034   2000001
  lambda_call_hot.mt                 1008.94       1028.03        50000032         1
  lambda_closure_hot.mt              1115.82       1120.09        50000037         2
  generic_dispatch_hot.mt             949.98        952.30        40000086   2000012
  try_catch_finally_hot.mt            526.90        527.37        42058041   1002000
  switch_dispatch_hot.mt             2341.01       2346.23       203470471   3000000
  overload_dispatch_hot.mt           3454.77       3510.72        68000036   4000000
  abstract_dispatch_hot.mt           1576.12       1578.63        56000039   2000000
  cast_hot.mt                        1875.20       1906.84        78000054   2000000
  collections_hash_hot.mt             561.77        562.06        22507775         2
  collections_hash_user_class_hot.mt        755.49        764.72        25008286         2
  collections_hashset_hot.mt          325.01        328.04        14004666         1
  stream_pipeline_hot.mt              504.81        505.18         5055397    340009
  reflection_lookup_hot.mt           3088.35       3113.81        32600060   2400003
  pattern_match_hot.mt               1847.68       1862.16       145999989   3000000
  string_interpolation_hot.mt         209.89        210.46         7400025         0
  boxed_primitive_dispatch_hot.mt        941.87        949.93        32750064         0
  boxed_bool_dispatch_hot.mt         1058.40       1075.31        58500033         0
  boxed_string_dispatch_hot.mt        617.08        619.60        24227318         0
  box_unbox_hot.mt                   3168.24       3168.82        58000023   2000000
  static_call_hot.mt                 2081.49       2118.03       130000028   8000000
  linked_list_nested_hot.mt           373.88        374.18        12571276    160033
  method_chain_hot.mt                 254.72        255.68         4340239    340015
  string_build_call_hot.mt            123.70        124.92         4200025    100000
  deep_inheritance_hot.mt            1451.35       1461.89        34500026   3000000
  interface_dispatch_collections_hot.mt       1504.77       1515.77        61500216   2100007
  cast_miss_hot.mt                   1661.29       1666.19        65600051   2000000
  exception_throw_hot.mt              630.10        639.11         6450037    250001
  ic_transition_hot.mt                904.66        912.02        35280149   1260003
  switch_on_string_hot.mt             525.19        528.09        34000065   1000000
  substring_hot.mt                    222.63        224.17        13000023         0
  gc_churn_intense_hot.mt            1916.54       1916.56        46000022   1000000
  array_literal_alloc_hot.mt          392.86        394.24        29500020         0
  value_class_mut_hot.mt             2570.17       2592.30        58000027   2000000
  int_only_arith_hot.mt              1304.18       1315.69       140000020         0
  field_compare_hot.mt               2344.70       2361.68       123999992         0
  value_class_array_field_write.mt        536.56        536.95        42500189    250000
  null_narrowing_hot.mt              4089.15       4135.00       154000029   8000000
  null_guard_clause_hot.mt           3247.68       3272.65       126000029   6000000
  null_narrowing_while_hot.mt        4674.53       5066.38        93601786   8000050
  collection_foreach_lambda_hot.mt       2539.59       2544.22        35614923   2005511
  list_sort_hot.mt                    787.98        792.13        31006524    471528
  stream_distinct_hot.mt              518.99        523.75         6251806    320072
  map_iteration_hot.mt               1620.45       1656.96        22558187    822176
  stream_collect_hot.mt              1067.79       1078.74        22600413    825009
  list_iface_iteration_hot.mt        6098.58       6130.85        98199400   6011008
```

### Notes

- **Regressions, rechecked on their own** (`--benchmark=<file>`, same binary
  and pinning):
  - `array_multi_get` reproduces at 1133.68 ms. MYT-468 tracks it; the
    leading suspect is `b21623d4`, the weak sub-array view cache.
  - `cast_hot` takes 354.28 ms on its own, still +28% on June.
  - Three do not reproduce on their own, so their excess shows up only inside
    the full-suite process (not investigated further):
    - `string_interpolation_hot` 223.76 ms (+3%)
    - `reflection_lookup_hot` 1566.43 ms (+5%)
    - `overload_dispatch_hot` 535.63 ms (+5%)

    The in-suite excess also accounts for most of the gap between
    `string_interpolation_hot` with the JIT on (342.51) and with `--no-jit`
    (210.46) in the summaries. On its own, the JIT-on time is 223.76.
  - The June run recorded no affinity. Moves of 10–20% are within the
    cross-session drift that MYT-451 reports (up to 21.5% with the JIT on).
- **The largest improvements are path changes**, visible in the JIT-on
  instruction counts:
  - `polymorphic_field_hot` (42,000,094 → 10,588) and `switch_on_string_hot`
    (33,000,062 → 17,055) now run compiled where June interpreted them.
  - `collections_hash_hot` and `collections_hash_user_class_hot` dropped from
    502 to 2 calls.
  - `box_unbox_hot` dropped from 1000 to 500 calls.

  Movements with unchanged counts are not attributed to any cause.
- **MYT-617, fixed by MYT-570.** When this baseline was recorded,
  `map_iteration_hot` ran the `Int`-keyed (native-store) passes and the
  `GridKey` (script-path) passes in separate loops, because sharing one loop
  made `sumIntEntries` return 0 after JIT tier-up. MYT-570 fixed that
  (`vm/jit/NativeStoreCallGate`), so the script now runs one interleaved loop
  (same checksums); the numbers above are for the two-loop version and should
  be re-recorded with the next baseline. MYT-570 A/B, pinned to the P-cores,
  min of 2 runs, candidate vs a control built from `718d71af` with the same
  link procedure (so code placement is equal): `map_iteration_hot`
  1225.8 -> 1223.1 ms JIT, 1663.7 -> 1661.1 ms `--no-jit`;
  `collections_hash_hot` 304.4 -> 312.6 / 562.7 -> 585.0;
  `collections_hashset_hot` 140.2 -> 145.4 / 314.1 -> 321.1;
  `collections_hash_user_class_hot` 357.0 -> 367.2 / 766.5 -> 777.1;
  `method_dispatch` 103.2 -> 104.0 / 1480.1 -> 1506.3. Instruction and call
  counts are unchanged.
- **MYT-618.** With the JIT on, the sorted and reversed phases of
  `list_sort_hot` run slower than with `--no-jit`, and the gap grows with
  depth. The whole benchmark takes 1909 ms with the JIT on vs 792 ms with
  `--no-jit` here. Re-record when MYT-618 is fixed.
- **Temporary shapes.**
  - `list_iface_iteration_hot` uses an explicit iterator; it was written
    while for-each over a `List<T>` variable did not compile. That loop
    compiles since MYT-614 (item 1) and has its own benchmark,
    `list_iface_foreach_hot`, which is **not in the tables above yet**
    (added after this baseline was recorded).
  - `collection_foreach_lambda_hot` goes through `stream().forEach` until
    MYT-574 adds collection `forEach`.

  Record `list_iface_foreach_hot` with the next baseline; switch
  `collection_foreach_lambda_hot` and re-record when MYT-574 lands.
- **`docs/limitations.md:26`** still describes the MYT-254 stream hang. Given
  the M = 16 result above and MYT-254's Done status, that text looks stale.
  It is not changed on this branch.
- **Format, coordinated with MYT-449 and MYT-451.**
  - This section keeps the established text summary (warmup 1, measured 3,
    in-suite median) so it diffs against earlier sections. It adds the
    `--no-jit` summary and the affinity.
  - MYT-451's interpreter-tier record is still To Do and blocked by MYT-449.
    That record covers 7 iterations, `--benchmark-output=json` with
    per-iteration samples, an IC-only column and an archived binary.
  - The runner has no `--ic-only` flag yet.
  - MYT-451 should cover the six MYT-568 scripts too; the suite is now 72
    scripts, not 64.
  - Per MYT-449, `instructions` and `calls` come from the first measured
    iteration only, and lambda invocations are not counted in `calls`. For
    example, `lambda_call_hot` reports `calls = 1` under `--no-jit`.
- **Largest wall-time costs** (JIT-on median over 1 s):
  - `reflection_lookup_hot` 2207
  - `list_sort_hot` 1909
  - `list_iface_iteration_hot` 1432
  - `map_iteration_hot` 1228
  - `array_multi_get` 1119
  - `async_await_chain` 1119
  - `collection_foreach_lambda_hot` 1023
