// A compiled function that awaits promises which are settled already, called
// from a compiled loop. It never waits, and must not pay for being able to:
// in async_await_chain.mt and async_await_tight_loop.mt the `await` is in the
// loop, here it is in the callee.
// TARGET: ~1-3s on dev machine. Adjust N if first run lands outside that range.

import { Int } from "../lib/primitives/Int.mt";

function async leaf(int x): Promise<Int> { return new Int(x * 2 + 1); }

function async mid(int x): Promise<Int> {
    Int a = await leaf(x);
    Int b = await leaf(a.getValue());
    return new Int(a.getValue() + b.getValue());
}

function async run(int n): Promise<Int> {
    int total = 0;
    for (int i = 0; i < n; i = i + 1) {
        total = (total * 31 + (await mid(i)).getValue()) % 1000003;
    }
    return new Int(total);
}

int N = 1000000;
Int result = await run(N);
print("async_await_settled_callee_hot total=" + result.getValue());
