// Regression test for MYT-265.
// The hot async function is compiled after 100 calls. From then on its await
// meets a pending promise in compiled code, which hands the call over: it goes
// on later, with its parameter.

import { Int } from "../../lib/primitives/Int.mt";

print("=== Pending Await Suspend (JIT-warmed) ===");

function async hotResolve(int i): Promise<Int> {
    await delay(1);
    return new Int(i);
}

function async main(): Promise<Int> {
    int sum = 0;
    for (int i = 1; i <= 200; i = i + 1) {
        Int v = await hotResolve(i);
        sum = sum + v.getValue();
    }
    print("sum=" + sum);
    print("OK");
    return new Int(sum);
}

main();
