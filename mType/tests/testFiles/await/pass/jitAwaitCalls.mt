// MYT-694: a pending await below interface calls, generic methods, async lambdas and
// functions without a result.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
int LATE = 120;
int N = 124;
int n0 = 0;
string trace = "";
function async quick(int i): Promise<Int> { return new Int(i); }
function async slow(int i): Promise<Int> { await delay(0); return new Int(i); }
function pick(int i): Promise<Int> { if (i < LATE) { return quick(i); } return slow(i); }
function async tick(int i): Promise<void> { await pick(i); n0 = n0 + 1; if (i >= LATE) { trace = trace + "t" + i; } }
function async ticks(int i): Promise<void> { Promise<void> a = tick(i); Promise<void> b = tick(i + 1); await b; await a; n0 = n0 + 100; }
interface Shape { function area(int i): Promise<Int>; }
class Sq implements Shape { public constructor() {} public function async area(int i): Promise<Int> { int k = i * i; await pick(i); return new Int(k); } }
class Ci implements Shape { private int r = 3; public constructor() {} public function async area(int i): Promise<Int> { Int v = await pick(i); return new Int(this.r * v.getValue()); } }
class G { public constructor() {} 
  public function async <T> isIt(Object o, int i): Promise<Int> { int before = o isClassOf T ? 1 : 0; await pick(i); int after = o isClassOf T ? 1 : 0; return new Int(before * 10 + after); } }
interface AsyncFn { function call(int x): Promise<Int>; }
function async viaLambda(int i): Promise<Int> { int k = i + 1; AsyncFn f = async (x) -> { Int v = await pick(x); return new Int(v.getValue() + k); }; Int a = await f.call(i); Int b = await f.call(a.getValue()); return new Int(a.getValue() * 1000 + b.getValue()); }
function async longString(int i): Promise<String> { return new String("a" + i + "b" + (await pick(i)).getValue() + "c" + 1.5 + "d" + (await pick(i + 1)).getValue() + "e" + true + "f" + n0); }
function plain(int i): int { Promise<void> p = tick(i); return i; }
function async deepThrow(int i): Promise<Int> { try { return await thrower(i); } finally { trace = trace + (i >= LATE ? "F" : ""); } }
function async thrower(int i): Promise<Int> { Int v = await pick(i); if (v.getValue() % 2 == 0) { throw new IllegalStateException("even " + i); } return v; }
function async main(): Promise<Int> {
    Shape[] shapes = [new Sq(), new Ci()];
    G g = new G(); int sum = 0;
    for (int i = 0; i < N; i++) {
        await ticks(i); Int a = await shapes[i % 2].area(i); Int b = await g.isIt<String>(new String("s"), i); Int c = await g.isIt<Int>(new String("s"), i);
        String s = await longString(i); int p = plain(i); string t = ""; Int l = await viaLambda(i); sum = sum + l.getValue() % 97;
        try { t = "" + (await deepThrow(i)).getValue(); } catch (IllegalStateException e) { t = e.getMessage(); }
        sum = sum + a.getValue() + b.getValue() + c.getValue() + p;
        if (i >= LATE - 1) { print(a.getValue() + " " + b.getValue() + " " + c.getValue() + " " + s.getValue() + " " + t + " " + n0); }
    }
    print(sum + " " + trace);
    return new Int(0);
}
await main();
