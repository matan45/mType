// A thousand calls wait at once for the same promise. Each round starts them
// all (every one is put aside at its first `await`), settles the promise, and
// awaits their results: many waiting calls, many reactions of one promise.
// The callee is compiled, so it is compiled code that is put aside.
// TARGET: ~1-3s on dev machine. Adjust ROUNDS if first run lands outside that range.

import { Int } from "../lib/primitives/Int.mt";

function async open(): Promise<Int> {
    await delay(0);
    return new Int(1);
}

function async work(int i, Promise<Int> gate): Promise<Int> {
    int k = i * 3;
    Int g = await gate;
    return new Int(k + g.getValue());
}

function async round(int calls, int seed): Promise<Int> {
    Promise<Int> gate = open();
    Promise<Int>[] waiting = new Promise<Int>[calls];
    for (int i = 0; i < calls; i = i + 1) {
        waiting[i] = work(seed + i, gate);
    }
    int total = 0;
    for (int i = 0; i < calls; i = i + 1) {
        total = (total + (await waiting[i]).getValue()) % 1000003;
    }
    return new Int(total);
}

function async run(int rounds, int calls): Promise<Int> {
    int total = 0;
    for (int r = 0; r < rounds; r = r + 1) {
        total = (total + (await round(calls, r)).getValue()) % 1000003;
    }
    return new Int(total);
}

int ROUNDS = 800;
Int result = await run(ROUNDS, 1000);
print("async_await_fanout total=" + result.getValue());
