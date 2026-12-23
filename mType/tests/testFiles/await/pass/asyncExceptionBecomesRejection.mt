import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
// An exception that leaves an async function rejects its promise: the call
// returns, the await throws. The same when the function is compiled, when a
// compiled caller runs it, and when native code (a string concatenation that
// runs toString) is in between.
function async failing(int a): Promise<Int> {
    if (a % 13 == 5) { throw new IllegalStateException("no " + a); }
    return new Int(1);
}
function async rethrown(int a): Promise<Int> { return new Int((await failing(a)).getValue() + 1); }
function async guarded(int a): Promise<Int> {
    int y = 0;
    try { y = (await failing(a)).getValue(); } catch (Exception e) { y = 50; }
    return new Int(y);
}
class Holder {
    public int a;
    public constructor(int a) { this.a = a; }
    public function toString(): string { string s = "kept"; Promise<Int> p = failing(this.a); s = s + this.a; return s; }
}
function text(int a): string { return "<" + new Holder(a) + ">"; }

function async main(): Promise<Int> {
    int calls = 0;
    int caught = 0;
    int sum = 0;
    int letters = 0;
    for (int i = 0; i < 600; i++) {
        int a = i % 17;
        try { Promise<Int> p = failing(a); calls++; sum = sum + (await p).getValue(); }
        catch (Exception e) { caught = caught + strLength(e.getMessage()); }
        try { sum = sum + (await rethrown(a)).getValue(); } catch (IllegalStateException e) { caught = caught + 100; }
        sum = sum + (await guarded(a)).getValue();
        letters = letters + strLength(text(a));
    }
    print(calls); print(caught); print(sum); print(letters);
    return new Int(0);
}
await main();
