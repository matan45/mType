// MYT-622: a local a lambda assigned is read correctly by every reader that
// takes locals straight from the operand stack: type-quickened loads, OSR and
// compiled loops, `xs.length`, and call sites fused with their receiver load.
// The lambda's store lives in the function's shared frame; once no lambda
// holds that frame it is copied back to the stack.
// Under the JIT the hot loop in afterLambdaHotLoop() read the stale stack copy
// (sum 0, later 3500 instead of 1400000) while the interpreter was right.

import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/functional/Supplier.mt";
import * from "../../lib/primitives/Int.mt";

function run(Consumer<Int> c, Int x): void { c.accept(x); }

function afterLambdaHotLoop(): void {
    int calls = 0;
    run(k -> { calls = calls + 7; }, new Int(1));
    int sum = 0;
    for (int i = 0; i < 200000; i++) { sum = sum + calls; }
    print("hot loop: " + sum + " " + calls);
}

// The loads in the loop are quickened before the lambda exists.
function quickenedThenLambda(int rounds): int {
    int acc = 0;
    int seen = 0;
    int r = 0;
    while (r < rounds) {
        seen = seen + acc;
        acc = acc + 1;
        r = r + 1;
    }
    run(k -> { acc = acc + 1000; }, new Int(1));
    seen = seen + acc;
    return seen;
}

function arrayReassigned(): void {
    int[] xs = new int[2];
    run(k -> { xs = new int[9]; }, new Int(1));
    print("array length: " + xs.length);
    run(k -> { xs = new int[4]; print("array length, inside: " + xs.length); }, new Int(1));
    print("array length: " + xs.length);
}

class Counter {
    public int n;
    public constructor() { this.n = 0; }
    public function bump(): void { this.n = this.n + 1; }
}

// The c.bump() call site is warmed before a lambda replaces c.
function objectReassigned(bool swap): int {
    Counter c = new Counter();
    for (int i = 0; i < 5; i++) { c.bump(); }
    if (swap) { run(k -> { c = new Counter(); }, new Int(1)); }
    c.bump();
    return c.n;
}

// A lambda that outlives the function keeps its variable.
function makeCounter(): Supplier<Int> {
    int n = 0;
    return () -> { n = n + 1; return new Int(n); };
}

class Pair {
    public Supplier<Int> inc;
    public Supplier<Int> read;
    public constructor(Supplier<Int> inc, Supplier<Int> read) { this.inc = inc; this.read = read; }
}

// Two escaping lambdas share one variable.
function makePair(): Pair {
    int n = 10;
    Supplier<Int> inc = () -> { n = n + 1; return new Int(n); };
    Supplier<Int> read = () -> new Int(n);
    return new Pair(inc, read);
}

class Host {
    private int total;
    public constructor() { this.total = 0; }
    public function go(): int {
        int local = 0;
        run(k -> { local = local + 1; this.total = this.total + 10; }, new Int(1));
        run(k -> { local = local + 2; this.total = this.total + 20; }, new Int(1));
        return local * 1000 + this.total;
    }
}

afterLambdaHotLoop();
print("quickened: " + quickenedThenLambda(3) + " " + quickenedThenLambda(3) + " " + quickenedThenLambda(500));
arrayReassigned();
print("object: " + objectReassigned(false) + " " + objectReassigned(true) + " " + objectReassigned(false) + " " + objectReassigned(true));
Supplier<Int> c1 = makeCounter();
Supplier<Int> c2 = makeCounter();
print("escaped: " + c1.get().getValue() + " " + c1.get().getValue() + " " + c2.get().getValue() + " " + c1.get().getValue());
Pair p = makePair();
p.inc.get();
p.inc.get();
print("shared: " + p.read.get().getValue());
print("method: " + new Host().go());

// A block-scoped local of the top-level script.
{
    int blockLocal = 5;
    run(k -> { blockLocal = blockLocal + 1; }, new Int(1));
    run(k -> { blockLocal = blockLocal + 2; }, new Int(1));
    print("top-level block: " + blockLocal);
}

// Expected output:
// hot loop: 1400000 7
// quickened: 1006 1006 126250
// array length: 9
// array length, inside: 4
// array length: 4
// object: 6 1 6 1
// escaped: 1 2 1 3
// shared: 12
// method: 3030
// top-level block: 8
