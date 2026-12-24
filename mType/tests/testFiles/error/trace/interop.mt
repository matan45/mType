// MYT-743: calls that go through native code or the library, between compiled
// and interpreted callers.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/exceptions/InvocationTargetException.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

function check(int n, string what): int {
    if (n > 11) { throw new Exception(what); }
    return n;
}

class Item {
    public int id;
    public constructor(int id) { this.id = id; }
    @Override
    public function toString(): string { return "item " + check(this.id, "toString"); }
    @Override
    public function hashCode(): int { return check(this.id, "hashCode"); }
    @Override
    public function equals(Object other): bool { return check(this.id, "equals") == 1; }
    public function run(int n): int { return check(n, "run"); }
    public static function start(int n): int { return check(n, "start"); }
}
class Range implements Iterable<Int> {
    private int count;
    public constructor(int count) { this.count = count; }
    public function iterator(): Iterator<Int> { return new Steps(this.count); }
    public function toArray(): Int[] { return new Int[0]; }
}
class Steps implements Iterator<Int> {
    private int count;
    private int at;
    public constructor(int count) { this.count = count; this.at = 0; }
    public function close(): void {}
    public function hasNext(): bool { return this.at < this.count; }
    public function next(): Int { this.at = this.at + 1; return new Int(check(this.at, "next")); }
}

function join(Item item): string { return "[" + item + "]"; }
function each(int count): int {
    int sum = 0;
    for (Int n : new Range(count)) { sum = sum + n.getValue(); }
    return sum;
}
function apply(Function<Int, Int> f, int n): int { Int r = f.apply(new Int(n)); return r.getValue(); }
function mapped(int n): int { return apply(x -> new Int(check(x.getValue(), "lambda") + 1), n); }
function list(ArrayList<Int> items, int n): int { return items.get(n).getValue(); }
function put(HashMap<Item, Int> items, int n): int { items.put(new Item(n), new Int(n)); return n; }
function sorted(ArrayList<Int> items, int n): int {
    items.sort((a, b) -> check(n, "comparator") - n + a.getValue() - b.getValue());
    return items.get(0).getValue();
}
function invoked(Method method, Object? target, int n): int {
    Int result = (Int) method.invoke(target, [new Int(n)]);
    return result.getValue();
}

ArrayList<Int> items = new ArrayList<Int>();
for (int i = 0; i < 12; i++) { items.add(new Int(20 - i)); }
HashMap<Item, Int> map = new HashMap<Item, Int>();
Method method = Class::forName("Item").getMethod("run", 1);
Method starter = Class::forName("Item").getMethod("start", 1);

function run(int kind, int n): string {
    if (kind == 0) { return join(new Item(n)); }
    if (kind == 1) { return "" + each(n); }
    if (kind == 2) { return "" + mapped(n); }
    if (kind == 3) { return "" + list(items, n); }
    if (kind == 4) { return "" + put(map, n); }
    if (kind == 5) { return "" + sorted(items, n); }
    if (kind == 6) { return "" + invoked(method, new Item(1), n); }
    if (kind == 7) { return "" + invoked(starter, null, n); }
    return "";
}

for (int kind = 0; kind < 8; kind++) {
    for (int n = 0; n < 13; n++) {
        try {
            string result = run(kind, n);
            if (n > 10) { print(result); }
        } catch (InvocationTargetException e) {
            print("invoke: " + e.getMessage());
            print(e.getStackTrace());
            Exception? cause = e.getCause();
            if (cause != null) { print(cause.getStackTrace()); }
        } catch (Exception e) {
            print(e.getMessage());
            print(e.getStackTrace());
        }
    }
}
