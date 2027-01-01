// JIT-warmed twin of asyncLoopVarAcrossAwait. The hot async function is called
// 200 times; each call waits, and reads a variable then that it set before.
// Compiled code hands its variables over to the call that waits.

import { Int } from "../../lib/primitives/Int.mt";

print("=== Async Loop Var Across Await (JIT-warmed) ===");

function async hotLoopVar(int seed): Promise<Int> {
    int snapshot = seed;
    await delay(1);
    int recovered = snapshot;
    return new Int(recovered);
}

function async main(): Promise<Int> {
    int total = 0;
    for (int i = 1; i <= 200; i = i + 1) {
        Int v = await hotLoopVar(i);
        total = total + v.getValue();
    }
    print("total=" + total);
    print("OK");
    return new Int(total);
}

main();
