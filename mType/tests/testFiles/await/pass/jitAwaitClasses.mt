// MYT-694: a pending await in compiled methods, and in branches, loops and nested
// try statements of a function that is no hot loop.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
int LATE = 120;
int N = 123;
function async quick(int i): Promise<Int> { return new Int(i); }
function async slow(int i): Promise<Int> { await delay(0); return new Int(i); }
function pick(int i): Promise<Int> { if (i < LATE) { return quick(i); } return slow(i); }
interface IntFn { function apply(int x): int; }
class Base {
    protected int b = 1;
    public constructor() {}
    public function async calc(int i): Promise<Int> { Int v = await pick(i); this.b = this.b + 1; return new Int(v.getValue() + this.b); }
}
class Derived extends Base {
    private int secret = 5;
    private static int counter = 0;
    public constructor() : super() {}
    public function async calc(int i): Promise<Int> {
        Int s = await super.calc(i);
        this.secret = this.secret + 1;
        Int t = await pick(i);
        Derived::bump();
        return new Int(s.getValue() + this.hidden() + t.getValue());
    }
    private function hidden(): int { return this.secret; }
    private static function bump(): void { Derived::counter = Derived::counter + 1; }
    public static function async count(int i): Promise<Int> {
        Derived::bump();
        Int v = await pick(i);
        Derived::bump();
        Derived d = new Derived();
        return new Int(Derived::counter + v.getValue() + d.hidden());
    }
}
class Holder<T> {
    private T item;
    public constructor(T item) { this.item = item; }
    public function async swap(T other, int i): Promise<T> {
        T old = this.item;
        Int v = await pick(i);
        this.item = other;
        ArrayList<T> l = new ArrayList<T>();
        l.add(old);
        await pick(i);
        return l.get(0);
    }
}
function async byValue(int i): Promise<Int> {
    ArrayList<IntFn> fns = new ArrayList<IntFn>();
    for (int j = 0; j < 3; j++) { int c = j * i; fns.add((x) -> x + c); Int v = await pick(j + i); }
    int t = 0;
    for (IntFn f : fns) { t = t * 10 + f.apply(1); await pick(i); }
    return new Int(t);
}
function async reassigned(int i): Promise<Int> {
    int k = i;
    IntFn f = (x) -> x * 2;
    int a = f.apply(k);
    k = k + 1;
    await pick(i);
    k = k + 1;
    int c = f.apply(k);
    k = k + c;
    await pick(i);
    IntFn g = (x) -> x + k;
    return new Int(g.apply(a));
}
function async boolsAndMaps(int i): Promise<String> {
    HashMap<Int, String> m = new HashMap<Int, String>();
    bool odd = i % 2 == 1;
    m.put(new Int(i), new String("v" + i));
    bool both = odd == ((await pick(i)).getValue() > 3);
    String got = m.get(new Int((await pick(i)).getValue()));
    float f = 1.25;
    f = f * i + (await pick(i)).getValue();
    int[][] grid = new int[2][3];
    grid[1][(await pick(i)).getValue() % 3] = i;
    int[] row = grid[1];
    row[0] = row[0] + (await pick(i)).getValue();
    string s = both + "," + got.getValue() + "," + f + "," + row[0] + row[1] + row[2];
    return new String(s);
}
function async nestedTry(int i): Promise<String> {
    string log = "";
    for (int j = 0; j < 3; j++) {
        try {
            try { if (j == 1) { throw new IllegalStateException("j" + j); } Int v = await pick(i); if (j == 2) { break; } log = log + "n"; }
            finally { Int w = await pick(i + j); log = log + "f" + w.getValue(); }
        } catch (IllegalStateException e) { await pick(i); log = log + e.getMessage(); continue; }
        finally { await pick(i); log = log + "F"; }
        log = log + ".";
    }
    return new String(log);
}
function async nullable(int i): Promise<Int?> { Int? r = null; Int v = await pick(i); if (v.getValue() % 2 == 0) { r = v; } await pick(i); return r; }
function async ternary(int i): Promise<Int> { return new Int(1 + (i % 2 == 0 ? (await pick(i)).getValue() : 7) * (await pick(2)).getValue()); }
function async whiles(int i): Promise<Int> { int n = 0; while ((await pick(i)).getValue() + n < i + 3) { n = n + 1; } do { n = n + 2; } while ((await pick(n)).getValue() < 6); return new Int(n); }
function async switches(int i): Promise<Int> { int r = 0; switch ((await pick(i)).getValue() % 3) { case 0: r = 10; break; case 1: r = (await pick(i)).getValue(); break; default: r = 30; } return new Int(r); }
function async main(): Promise<Int> {
    Derived d = new Derived();
    Holder<String> h = new Holder<String>(new String("h0"));
    for (int i = 0; i < N; i++) {
        Int a = await d.calc(i); Int b = await Derived::count(i); String c = await h.swap(new String("h" + (i + 1)), i);
        Int e = await byValue(i); Int f = await reassigned(i); String g = await boolsAndMaps(i); String k = await nestedTry(i);
        Int? n = await nullable(i); Int t = await ternary(i); Int w = await whiles(i); Int s = await switches(i);
        if (i >= LATE - 1) {
            print(a.getValue() + " " + b.getValue() + " " + c.getValue() + " " + e.getValue() + " " + f.getValue() + " " + g.getValue() + " " + k.getValue());
            print("  " + (n == null) + " " + t.getValue() + " " + w.getValue() + " " + s.getValue());
        }
    }
    return new Int(0);
}
await main();
