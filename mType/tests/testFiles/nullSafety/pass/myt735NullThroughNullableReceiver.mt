// MYT-735: null goes through a receiver whose type argument is nullable, and
// into a member of an unbounded T inside the class (MYT-280).
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/collections/ArrayList.mt";
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Box<T> {
    public T v;
    public constructor(T v) { this.v = v; }
    public function clear(): void { this.v = null; }
    public function copyTo(Box<T> other): void { other.v = null; other.v = this.v; }
}
interface Sink<T> {
    function take(T item): string;
    function maybe(T? item): string;
}
class PrintSink<T> implements Sink<T> {
    public constructor() {}
    public function take(T item): string { return item == null ? "null" : "item"; }
    public function maybe(T? item): string { return item == null ? "null" : "item"; }
}
class Feeder<T> {
    private Sink<T> sink;
    public constructor(Sink<T> sink) { this.sink = sink; }
    public function feed(): string { return this.sink.take(null); }
}

Box<Apple?> loose = new Box<Apple?>(new Apple(1));
loose.v = null;
print(loose.v == null);
Box<Apple> strict = new Box<Apple>(new Apple(2));
strict.copyTo(new Box<Apple>(new Apple(3)));
strict.v = new Apple(4);
print(strict.v.grams);
strict.clear();
print(strict.v == null);

Sink<Apple?> open = new PrintSink<Apple?>();
Sink<Apple> closed = new PrintSink<Apple>();
Apple? none = null;
print(open.take(null) + " " + open.take(none) + " " + open.take(new Apple(1)));
print(closed.maybe(null) + " " + closed.maybe(none) + " " + closed.take(new Apple(1)));
none = new Apple(5);
if (none != null) { print(closed.take(none)); }
print(new Feeder<Apple>(closed).feed());
Map<Int, Apple?> map = new HashMap<Int, Apple?>();
map.put(new Int(1), null);
print(map.size());
List<Apple?> list = new ArrayList<Apple?>();
try { list.add(null); } catch (IllegalArgumentException e) { print(e.getMessage()); }

// Expected output:
// true
// 4
// true
// null null item
// null null item
// item
// null
// 1
// ArrayList.add: element cannot be null
