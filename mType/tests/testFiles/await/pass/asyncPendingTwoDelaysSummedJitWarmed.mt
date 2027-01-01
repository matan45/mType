// JIT-warmed twin of asyncPendingTwoDelaysSummed. The hot async function is
// called 130 times, and the JIT compiles it after 100. Compiled code hands the
// call over at the first await, and it waits once more after that.

import { Int } from "../../lib/primitives/Int.mt";

print("=== Async Pending Two Delays Summed (JIT-warmed) ===");

function async hotTwoDelays(int i): Promise<Int> {
    await delay(1);
    int mid = i;
    await delay(1);
    return new Int(mid + i);
}

function async main(): Promise<Int> {
    int total = 0;
    for (int i = 1; i <= 130; i = i + 1) {
        Int v = await hotTwoDelays(i);
        total = total + v.getValue();
    }
    print("total=" + total);
    print("OK");
    return new Int(total);
}

main();
