import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
// MYT-727: in `Holder<Apple?>` T is `Apple?`: null goes in, and what comes out
// is used after a null check.
class Apple {
    public int grams = 4;
    public constructor() { }
}
class Holder<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function get(): T { return this.value; }
    public function set(T value): void { this.value = value; }
}
class Tray extends Holder<Apple?> {
    public constructor() : super(null) { }
    public function grams(): int {
        Apple? own = this.value;
        return own == null ? 0 : own.grams;
    }
}
class Row<T> implements Iterable<T> {
    public T first;
    public constructor(T first) { this.first = first; }
    public function iterator(): Iterator<T> { return new RowIterator<T>(this.first); }
    public function toArray(): T[] { return new T[0]; }
}
class RowIterator<T> implements Iterator<T> {
    private T item;
    private bool done = false;
    public constructor(T item) { this.item = item; }
    public function hasNext(): bool { return !this.done; }
    public function next(): T { this.done = true; return this.item; }
    public function close(): void { }
}
function gramsOf(Apple? a): int { return a == null ? 0 : a.grams; }

Holder<Apple?> h = new Holder<Apple?>(null);
print(h.get() == null);
h.set(new Apple());
Apple? a = h.get();
if (a != null) { print(a.grams); }
h.set(null);
print(gramsOf(h.get()));
h.value = new Apple();
print(gramsOf(h.value));
h.value = null;
print(gramsOf(h.value));

Tray tray = new Tray();
print(tray.grams());
tray.set(new Apple());
print(tray.grams());
tray.set(null);
print(gramsOf(tray.get()));

Holder<Apple?>[] row = new Holder<Apple?>[1];
row[0] = h;
print(gramsOf(row[0].get()));

for (Apple? each : new Row<Apple?>(null)) { print(gramsOf(each)); }

// An argument that is not nullable keeps its results non-null.
Holder<Apple> plain = new Holder<Apple>(new Apple());
print(plain.get().grams + plain.value.grams);
for (Apple each : new Row<Apple>(new Apple())) { print(each.grams); }
// `Holder<Apple?>` is the same class at run time.
print(h isClassOf Holder<Apple>);
