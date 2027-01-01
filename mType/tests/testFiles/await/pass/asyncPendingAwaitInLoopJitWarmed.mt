// Regression test for MYT-265.
// A hot async function that has to wait in its own loop is called 120 times:
// the JIT compiles it after 100, and each delay costs a whole timer tick on
// Windows. Compiled code hands the call over at its first await; it goes on
// with the counter of the loop and the sum, and waits again.

import { Int } from "../../lib/primitives/Int.mt";

print("=== Pending Await In Loop (JIT-warmed) ===");

function async hotLoopAwait(int n): Promise<Int> {
    int s = 0;
    for (int i = 1; i <= n; i = i + 1) {
        await delay(1);
        s = s + i;
    }
    return new Int(s);
}

function async main(): Promise<Int> {
    int total = 0;
    for (int i = 0; i < 120; i = i + 1) {
        Int v = await hotLoopAwait(2);
        total = total + v.getValue();
    }
    print("total=" + total);
    print("OK");
    return new Int(total);
}

main();
