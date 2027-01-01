// MYT-694: what a compiled function holds at a pending await: variables, operands,
// stack objects, handlers, type arguments, captured variables.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Bool.mt";
int LATE = 120;
int N = 123;
int effects = 0;
function async quick(int i): Promise<Int> { return new Int(i); }
function async slow(int i): Promise<Int> { await delay(0); return new Int(i); }
function async slowFail(int i): Promise<Int> { await delay(0); throw new IllegalStateException("late " + i); }
function async quickFail(int i): Promise<Int> { throw new IllegalStateException("early " + i); }
function pick(int i): Promise<Int> { effects = effects + 1; if (i < LATE) { return quick(i); } return slow(i); }
function pickFail(int i): Promise<Int> { effects = effects + 1; if (i < LATE) { return quickFail(i); } return slowFail(i); }
class Pt { public int x; public int y; public constructor(int a, int b) { this.x = a; this.y = b; } public function sum(): int { return this.x + this.y; } }

function async locals(int i): Promise<String> {
    int a = i * 3; float f = 0.5 * i; bool b = i % 2 == 0; string s = "s" + i; Int o = new Int(i + 100); int[] arr = [i, i + 1];
    Int v = await pick(i);
    return new String(a + "|" + f + "|" + b + "|" + s + "|" + o.getValue() + "|" + arr[1] + "|" + v.getValue());
}
function add3(int a, float b, int c): float { return a + b * c; }
function async operands(int i): Promise<String> {
    float r = add3(i + 1, 1.5, (await pick(i)).getValue()) + (await pick(i + 1)).getValue();
    string t = "x" + i + "-" + (await pick(i)).getValue() + "-" + (i * 2 > 5 && (await pick(i)).getValue() > 3);
    return new String(r + " " + t);
}
function async promoted(int i): Promise<Int> {
    Pt p = new Pt(i, 7);
    int before = p.sum();
    Int v = await pick(i);
    p.x = p.x + 1;
    { Pt q = new Pt(p.x, 1); Int w = await pick(i); before = before + q.sum() + w.getValue(); }
    return new Int(before * 1000 + p.sum() + v.getValue());
}
class Box { 
    private int base; 
    public constructor(int b) { this.base = b; }
    public function async add(int i): Promise<Int> { this.base = this.base + 1; Int v = await pick(i); this.base = this.base + 1; return new Int(this.base + v.getValue()); }
    public static function async twice(int i): Promise<Int> { int k = i; Int v = await pick(i); return new Int(k + v.getValue()); }
}
function async tries(int i): Promise<String> {
    string log = "";
    try { log = log + "a"; Int v = await pickFail(i); log = log + "never"; }
    catch (IllegalStateException e) { log = log + "c" + e.getMessage(); Int w = await pick(i); log = log + w.getValue(); }
    finally { Int z = await pick(i + 1); log = log + "f" + z.getValue(); }
    return new String(log);
}
function async rethrows(int i): Promise<Int> {
    try { Int v = await pick(i); throw new IllegalStateException("own " + v.getValue()); }
    finally { Int z = await pick(i); effects = effects + 1000; }
}
function async returnsInTry(int i): Promise<Int> {
    try { return new Int((await pick(i)).getValue() + 5); } finally { await pick(i); effects = effects + 1; }
}
function async <T> generic(T item, int i): Promise<Bool> {
    Int v = await pick(i);
    return new Bool(item isClassOf T);
}
function async captures(int i): Promise<Int> {
    int k = i * 2;
    int total = 0;
    ArrayList<Int> list = new ArrayList<Int>();
    for (int j = 0; j < 3; j++) { list.add(new Int(j + k)); }
    Int v = await pick(i);
    for (Int e : list) { Int w = await pick(e.getValue() - k); total = total + e.getValue() + w.getValue(); }
    return new Int(total + v.getValue());
}
interface IntFn { function apply(int x): int; }
function async lambdas(int i): Promise<Int> {
    int k = i * 2;
    IntFn f = (x) -> x + k;
    int a = f.apply(1);
    Int v = await pick(i);
    int b = f.apply(2);
    return new Int(a * 1000 + b + v.getValue() + k);
}
function async callsTwo(int i): Promise<Int> {
    Int a = await Box::twice(i); Int b = await captures(i);
    return new Int(a.getValue() + b.getValue());
}
function async main(): Promise<Int> {
    Box box = new Box(0);
    for (int i = 0; i < N; i++) {
        String a = await locals(i); String b = await operands(i); Int c = await promoted(i);
        Int d = await box.add(i); Int e = await Box::twice(i); String f = await tries(i);
        string g = "";
        try { await rethrows(i); } catch (IllegalStateException x) { g = x.getMessage(); }
        Int h = await returnsInTry(i); Bool m = await generic<Int>(new Int(i), i); Int n = await captures(i); Int o = await lambdas(i); Int p = await callsTwo(i);
        if (i >= LATE - 1) { print(a.getValue() + " ; " + b.getValue() + " ; " + c.getValue() + " ; " + d.getValue() + " ; " + e.getValue() + " ; " + f.getValue() + " ; " + g + " ; " + h.getValue() + " ; " + m.getValue() + " ; " + n.getValue() + " ; " + o.getValue() + " ; " + p.getValue()); }
    }
    print("effects " + effects);
    return new Int(0);
}
await main();
