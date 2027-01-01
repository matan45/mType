// MYT-694: every 50th await of a hot loop is pending. Several such loops wait at once.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
import * from "../../lib/collections/ArrayList.mt";
int EVERY = 50;
int N = 700;
int fx = 0;
function async quick(int i): Promise<Int> { return new Int(i); }
function async slow(int i): Promise<Int> { await delay(0); return new Int(i); }
function async slowFail(int i): Promise<Int> { await delay(0); throw new IllegalStateException("L" + i); }
function pick(int i): Promise<Int> { fx = fx + 1; if (i % EVERY != EVERY - 1) { return quick(i); } return slow(i); }
function pickFail(int i): Promise<Int> { fx = fx + 1; if (i % EVERY != EVERY - 1) { return quick(i); } return slowFail(i); }
class Pt { public int x; public int y; public constructor(int a, int b) { this.x = a; this.y = b; } public function len(): int { return this.x + this.y; } }
interface IntFn { function apply(int x): int; }
function async promotedLoop(int n): Promise<Int> {
    int s = 0;
    for (int i = 0; i < n; i++) {
        Pt p = new Pt(i, 1);
        if (i % 3 == 0) { Pt q = new Pt(p.x, 2); int w = (await pick(i)).getValue(); s = (s + q.x * q.y + w) % 100003; }
        p.x = p.x + (await pick(i + 1)).getValue();
        s = (s * 3 + p.x + p.y) % 100003;
    }
    return new Int(s);
}
function async operandLoop(int n): Promise<Int> {
    int s = 0; float f = 0.0; int[] a = new int[8];
    for (int i = 0; i < n; i++) {
        s = (s * 5 + (i % 7) * (await pick(i)).getValue()) % 100003;
        a[i % 8] = a[(i + 3) % 8] + (await pick(i)).getValue();
        f = f * 0.5 + (await pick(i)).getValue();
        s = s + a[i % 8] % 11;
    }
    return new Int(s + (f > 100.0 ? 1 : 2));
}
function async tryLoop(int n): Promise<Int> {
    int s = 0; int caught = 0; int fin = 0;
    for (int i = 0; i < n; i++) {
        try { s = (s * 7 + (await pickFail(i)).getValue()) % 100003; if (i % 11 == 0) { continue; } s = s + 1; }
        catch (IllegalStateException e) { caught = caught + 1; s = s + (await pick(i)).getValue(); }
        finally { fin = fin + (await pick(i)).getValue() % 2 + 1; }
    }
    return new Int(s * 10000 + caught * 100 + fin % 100);
}
function async lambdaLoop(int n): Promise<Int> {
    int s = 0;
    for (int i = 0; i < n; i++) { int k = i % 13; IntFn g = (x) -> x + k; int b = (await pick(i)).getValue(); s = (s + g.apply(b)) % 100003; }
    return new Int(s);
}
function async forEachLoop(int n): Promise<Int> {
    ArrayList<Int> xs = new ArrayList<Int>();
    for (int i = 0; i < n; i++) { xs.add(new Int(i)); }
    int s = 0;
    for (Int e : xs) { s = (s * 3 + e.getValue() + (await pick(e.getValue())).getValue()) % 100003; for (Int z : xs) { s = s + 1; if (s % 5 == 0) { break; } } }
    return new Int(s);
}
function async escapesLoop(int n): Promise<Int> { int s = 0; for (int i = 0; i < n; i++) { s = s + (await pickFail(i)).getValue(); } return new Int(s); }
function async nestedLoops(int n): Promise<Int> {
    int s = 0;
    for (int i = 0; i < n / 20; i++) { for (int j = 0; j < 20; j++) { if (j == 17) { break; } s = (s * 3 + (await pick(i * 20 + j)).getValue()) % 100003; } s = s + (await pick(i)).getValue(); }
    return new Int(s);
}
class Runner { 
  private int total = 0;
  public function async go(int n): Promise<Int> { for (int i = 0; i < n; i++) { this.total = (this.total * 3 + (await this.one(i)).getValue()) % 100003; } return new Int(this.total); }
  private function async one(int i): Promise<Int> { int before = this.total; Int v = await pick(i); if (before != this.total) { print("raced " + i); } return new Int(v.getValue() + 1); }
}
function startsMany(int n): Promise<Int>[] { Promise<Int>[] ps = new Promise<Int>[n]; for (int i = 0; i < n; i++) { ps[i] = pick(i); fx = fx + 1; } return ps; }
function async main(): Promise<Int> {
    Promise<Int> a = promotedLoop(N); Promise<Int> b = operandLoop(N); Promise<Int> c = tryLoop(N); Promise<Int> d = lambdaLoop(N);
    Promise<Int> e = forEachLoop(N); Promise<Int> f = nestedLoops(N); Runner r = new Runner(); Promise<Int> g = r.go(N);
    print("fx " + fx);
    Promise<Int>[] ps = startsMany(N); int t = 0; for (Promise<Int> p : ps) { t = t + (await p).getValue(); }
    print(t + " fx " + fx);
    try { await escapesLoop(N); } catch (IllegalStateException x) { print("escaped " + x.getMessage()); }
    print((await a).getValue() + " " + (await b).getValue() + " " + (await c).getValue() + " " + (await d).getValue() + " " + (await e).getValue() + " " + (await f).getValue() + " " + (await g).getValue() + " fx " + fx);
    return new Int(0);
}
await main();
