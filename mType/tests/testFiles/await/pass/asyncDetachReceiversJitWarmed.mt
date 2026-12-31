// The same receivers when their callers were compiled while nothing waited:
// each pending call still lets the caller go on.
import { Int } from "../../lib/primitives/Int.mt";

interface Step { function async run(int n): Promise<Int>; }

class Trace { public static int ended = 0; }

function async pause(int n): Promise<Int> { if (n < 0) { await delay(1); } return n; }

class Twice implements Step {
    private int factor = 2;
    public function async run(int n): Promise<Int> {
        int got = (await pause(n)).getValue();
        Trace::ended = Trace::ended + 1;
        return got * this.factor;
    }
    public static function async fixed(int n): Promise<Int> {
        int got = (await pause(n)).getValue();
        Trace::ended = Trace::ended + 1;
        return got + 1;
    }
}

class Thrice extends Twice {
    public constructor() : super() { }
    @Override
    public function async run(int n): Promise<Int> { return (await super.run(n)).getValue() + n; }
}

// Not async: compiled, and called with the waiting callee below it.
function start(Step step, int n): Promise<Int> { return step.run(n); }
function startFixed(int n): Promise<Int> { return Twice::fixed(n); }

function async main(): Promise<void> {
    Step[] steps = [new Twice(), new Thrice(), n -> pause(n)];
    int sum = 0;
    for (int i = 0; i < 600; i++) {
        sum = sum + (await start(steps[i % 3], i)).getValue() + (await startFixed(i)).getValue();
    }
    print("settled " + sum + ", ended " + Trace::ended);
    Trace::ended = 0;
    Promise<Int> a = start(steps[0], -10);
    Promise<Int> b = start(steps[1], -100);
    Promise<Int> c = start(steps[2], -1000);
    Promise<Int> d = startFixed(-10000);
    print("ended when all are called: " + Trace::ended);
    print((await a).getValue() + " " + (await b).getValue() + " " + (await c).getValue() + " " + (await d).getValue());
    print("ended " + Trace::ended);
}

main();
