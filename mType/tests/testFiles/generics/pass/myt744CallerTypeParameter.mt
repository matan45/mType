// MYT-744: the T written in a generic class is that class's own T, also in a
// call on an object whose class names its type parameter T.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Pair<A, B> {
    public A a;
    public B b;
    public constructor(A a, B b) { this.a = a; this.b = b; }
}

interface Source<T> {
    function get(): T;
    function <W> pairWith(W w): Pair<T, W>;
}

class Box<T> implements Source<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function get(): T { return this.item; }
    public function <W> pairWith(W w): Pair<T, W> { return new Pair<T, W>(this.item, w); }
    public function <W> with(W w): Box<W> { return new Box<W>(w); }
    public function <W> same(W w): W { return w; }
    public function <W> maybe(W w): W? { return w; }
    public function <W> many(W w): W[] { return [w, w]; }
    public function <W> put(W w, T item): W { this.item = item; return w; }
}

class Maker { public static function <T> make(T v): T { return v; } }

function <T> id(T v): T { return v; }

class Use<T> {
    public constructor() { }

    public function calls(Box<Int> box, T t): T {
        T field = box.with<T>(t).item;
        T same = box.same<T>(field);
        T? maybe = box.maybe<T>(same);
        T[] many = box.many<T>(maybe != null ? maybe : t);
        Pair<Int, T> pair = box.pairWith<T>(many[1]);
        T put = box.put<T>(pair.b, new Int(7));
        Int item = box.item;
        print(item + pair.a);
        return Maker::make<T>(id<T>(put));
    }

    public function throughInterface(Source<Int> source, T t): T {
        Pair<Int, T> pair = source.pairWith<T>(t);
        Int number = source.get();
        print(number + pair.a);
        return pair.b;
    }

    public function stores(Box<Int> box, T t): T {
        Box<T> own = new Box<T>(t);
        own.item = box.same<T>(t);
        box.item = new Int(20);
        print(box.item + 1);
        return own.item;
    }
}

// Here the T of the parent is Int, and the T of the child something else.
class Child<T> extends Box<Int> {
    public constructor(Int item) : super(item) { }
    public function both(T t): T {
        Int inherited = this.get();
        this.item = inherited;
        set(inherited);
        Pair<Int, T> pair = this.pairWith<T>(t);
        print(pair.a + get());
        return pair.b;
    }
    private function set(Int i): void { this.item = i; }
}

// The same with names of more than one letter.
class Holder<Item> {
    public Item item;
    public constructor(Item item) { this.item = item; }
    public function <Other> with(Other other): Holder<Other> { return new Holder<Other>(other); }
}
class HolderUse<Item> {
    public constructor() { }
    public function calls(Holder<Int> holder, Item item): Item {
        Item seen = holder.with<Item>(item).item;
        return seen;
    }
}

Use<String> use = new Use<String>();
print(use.calls(new Box<Int>(new Int(1)), new String("calls")));
print(use.throughInterface(new Box<Int>(new Int(2)), new String("interface")));
print(use.stores(new Box<Int>(new Int(3)), new String("stores")));
print(new Child<String>(new Int(4)).both(new String("child")));
print(new HolderUse<String>().calls(new Holder<Int>(new Int(5)), new String("holder")));
