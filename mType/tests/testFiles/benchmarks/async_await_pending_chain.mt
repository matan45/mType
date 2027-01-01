// One async function that has to wait in every iteration: `delay(0)` gives a
// promise that is still pending, so each `await` puts the call aside, leaves
// the loop and goes on from the event loop. The cost of a single suspension
// and resumption; async_await_tight_loop.mt never waits.
// TARGET: ~1-3s on dev machine. Adjust N if first run lands outside that range.

import { Int } from "../lib/primitives/Int.mt";

function async run(int n): Promise<Int> {
    int total = 0;
    for (int i = 0; i < n; i = i + 1) {
        await delay(0);
        total = (total * 31 + i) % 1000003;
    }
    return new Int(total);
}

int N = 1000000;
Int result = await run(N);
print("async_await_pending_chain total=" + result.getValue());
