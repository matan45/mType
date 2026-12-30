// MYT-752 (1): code that uses its type parameters as types of their own compiles
// and runs alike whether a class and the code that calls it use the same name for
// them (`T`), different ones (`T`, `Item`) or swapped ones.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Source<T> { function get(): T; }
interface Fn<A, B> { function apply(A value): B; }

class Box<T> implements Source<T> {
    public T item;
    public Box<T>? next = null;
    public T[]? all = null;

    public constructor(T item) { this.item = item; }

    @Override
    public function get(): T { return this.item; }
    public function put(T item): void { this.item = item; }
    public function chain(Box<T> next): Box<T> { this.next = next; return next; }
    public function keep(T[] values): int { this.all = values; return values.length; }
    public function map(Fn<T, T> change): void { this.item = change.apply(this.item); }
    public function <R> to(Fn<T, R> change): Box<R> { return new Box<R>(change.apply(this.item)); }
    public function copy(): Box<T> { return this.chain(new Box<T>(this.item)); }
    public function self(): Box<T> { Box<T> own = this; return own; }
    public static function <W> of(W item): Box<W> { return new Box<W>(item); }
}

class Crate<Item> extends Box<Item> {
    public Source<Item> source;

    public constructor(Item item) : super(item) { this.source = this; }
    public constructor(Item item, Box<Item> next) { this(item); super.chain(next); }

    public function refill(Item item): Item { super.put(item); put(this.get()); return this.source.get(); }
}

class Pair<K, V> {
    public K first;
    public V second;

    public constructor(K first, V second) { this.first = first; this.second = second; }

    public function swapped(): Pair<V, K> { return new Pair<V, K>(this.second, this.first); }
    public function withFirst(K first): Pair<K, V> { return new Pair<K, V>(first, this.second); }
}

function <T> wrap(T item): Box<T> { Box<T> box = new Box<T>(item); box.put(item); return box; }
function <Item> rewrap(Item item): Box<Item> { return wrap<Item>(wrap(item).get()); }
function <T> both(T a, T b): Box<T> { Box<T> box = Box::of<T>(a); return box.chain(new Box<T>(b)); }
function <T> source(Box<T> box): Source<T> { return box; }
function <T, U> crossed(Box<U> box, Fn<U, T> change): Box<T> { return box.to<T>(change); }
function <V, K> turned(Pair<V, K> pair): Pair<K, V> { return pair.swapped(); }
function <T> emptied(Box<T> box): Box<T> { box.put(null); return box; }
function <T> keepAll(Box<T> box, T value): int { T[] values = [value, box.get()]; return box.keep(values); }
function <T> twice(Box<T> box, Fn<T, T> change): T {
    box.map(change);
    box.map(value -> change.apply(value));
    return box.get();
}

Int one = 1;
Int two = 2;
String word = "word";

print(wrap(one).get());
print(rewrap(word).get());
print(both(one, two).get());
print(source(wrap(word)).get());
print(crossed<String, Int>(wrap(two), number -> word).get());
print(turned(new Pair<Int, String>(one, word)).first);
print(new Pair<Int, String>(one, word).withFirst(two).first);
print(emptied(wrap(one)).get() == null);
print(keepAll(wrap(one), two));
print(twice(wrap(one), number -> number + 1));

Crate<String> crate = new Crate<String>(word, wrap(word));
print(crate.refill("full"));
print(crate.copy().self().get());
Box<String>? next = crate.next;
print(next != null);
