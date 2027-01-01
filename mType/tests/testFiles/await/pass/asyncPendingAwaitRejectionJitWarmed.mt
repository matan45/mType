// Regression test for MYT-265.
// The hot async function is compiled, and each call awaits a promise that is
// rejected later. Compiled code hands the call over at the await; the
// exception arrives there, in the try around it.

import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

print("=== Pending Await Rejection (JIT-warmed) ===");

function async hotReject(): Promise<Int> {
    try {
        await delayReject(1, new Exception("boom"));
        return new Int(0);
    } catch (Exception e) {
        return new Int(1);
    }
}

function async main(): Promise<Int> {
    int caught = 0;
    for (int i = 0; i < 200; i = i + 1) {
        Int v = await hotReject();
        caught = caught + v.getValue();
    }
    print("caught=" + caught);
    print("OK");
    return new Int(caught);
}

main();
