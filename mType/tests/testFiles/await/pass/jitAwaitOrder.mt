// MYT-694: a call that waits in compiled code gives its caller the promise, and the
// caller goes on. The first 120 rounds make the functions hot, the last wait.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
int LATE = 120;
string trace = "";
function note(string s): void { trace = trace + s + " "; }
function async quick(int i): Promise<Int> { return new Int(i); }
function async slow(int i): Promise<Int> { await delay(0); return new Int(i); }
function async slowFail(int i): Promise<Int> { await delay(0); throw new IllegalStateException("late " + i); }
function pick(int i): Promise<Int> { if (i < LATE) { return quick(i); } return slow(i); }
function pickFail(int i): Promise<Int> { if (i < LATE) { return quick(i); } return slowFail(i); }
class Pt { public int x; public constructor(int a) { this.x = a; } }
class Svc {
    private int n = 0;
    public function async step(int i): Promise<Int> {
        if (i >= LATE) { note("m" + i); }
        this.n = this.n + 1;
        Int v = await pick(i);
        if (i >= LATE) { note("M" + i); }
        return new Int(v.getValue() + this.n);
    }
    public static function async sstep(int i): Promise<Int> {
        if (i >= LATE) { note("s" + i); }
        Pt p = new Pt(i);
        Int v = await pick(i);
        if (i >= LATE) { note("S" + i); }
        return new Int(v.getValue() + p.x);
    }
}
function async inner(int i): Promise<Int> {
    if (i >= LATE) { note("a" + i); }
    Int v = await pick(i);
    if (i >= LATE) { note("A" + i); }
    return new Int(v.getValue() + 1);
}
function async outer(int i): Promise<Int> {
    Promise<Int> p = inner(i);
    if (i >= LATE) { note("o" + i); }
    Int v = await p;
    if (i >= LATE) { note("O" + i); }
    return new Int(v.getValue() * 2);
}
function starts(int i, Svc s): Promise<Int> {
    Promise<Int> a = s.step(i);
    Promise<Int> b = Svc::sstep(i);
    if (i >= LATE) { note("p" + i); }
    if (i % 2 == 0) { return a; }
    return b;
}
function async fails(int i): Promise<Int> {
    try { Int v = await pickFail(i); return v; }
    catch (IllegalStateException e) { note("c" + i); Int w = await pick(i); note("C" + i); return new Int(0 - w.getValue()); }
    finally { if (i >= LATE) { note("f" + i); } }
}
function async escapes(int i): Promise<Int> { Int v = await pickFail(i); return new Int(v.getValue()); }
// Awaits it in time: nobody handles a rejection that is awaited later.
function async watches(int i): Promise<Int> {
    Promise<Int> p = escapes(i);
    if (i >= LATE) { note("w" + i); }
    try { return await p; }
    catch (IllegalStateException e) { note("x" + i); return new Int(-1000); }
}
function async main(): Promise<Int> {
    Svc s = new Svc();
    Promise<Int>[] all = new Promise<Int>[488];
    int k = 0;
    for (int i = 0; i < 122; i++) {
        all[k] = outer(i); all[k + 1] = starts(i, s); all[k + 2] = fails(i); all[k + 3] = watches(i); k = k + 4;
        if (i >= LATE) { note("|"); }
    }
    int sum = 0;
    for (int i = 0; i < k; i++) { sum = sum + (await all[i]).getValue(); }
    print(trace);
    print("sum " + sum);
    return new Int(0);
}
await main();
