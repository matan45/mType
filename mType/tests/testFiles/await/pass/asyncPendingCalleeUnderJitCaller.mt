// MYT-685, MYT-694 AC 4: a compiled plain function gets the pending promise of
// the async function it calls as a value and goes on; so does a compiled loop.
import { Int } from "../../lib/primitives/Int.mt";

class Trace { public static int resumed = 0; }

function async callee(int n): Promise<Int> {
    if (n >= 1000) { await delay(1); }
    Trace::resumed = Trace::resumed + 1;
    return n;
}

function caller(int n, Promise<Int>[] calls, int at): int {
    int before = Trace::resumed;
    calls[at] = callee(n);
    int during = Trace::resumed - before;
    return n * 10 + during;
}

function many(int start, int count, Promise<Int>[] calls): int {
    int sum = 0;
    for (int i = 0; i < count; i++) { sum = sum + caller(start + i, calls, i); }
    return sum;
}

function async main(): Promise<void> {
    Promise<Int>[] calls = new Promise<Int>[700];
    print("settled: " + many(0, 700, calls) + ", resumed " + Trace::resumed);
    print("waiting: " + many(1000, 200, calls) + ", resumed " + Trace::resumed);
    int sum = 0;
    for (int i = 0; i < 200; i++) { sum = sum + (await calls[i]).getValue(); }
    print("sum " + sum + ", resumed " + Trace::resumed);
}

main();
