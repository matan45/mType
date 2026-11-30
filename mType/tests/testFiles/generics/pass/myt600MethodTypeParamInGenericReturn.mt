// MYT-600: explicit method/function type arguments are substituted anywhere
// in the return type (`Bx<Item>`, `Two<Item, Item[]>`, `Bx<U[]>`), not only
// when the return type is a bare `T` or `T[]`. A multi-letter parameter used
// to leak as a class name, so `m.wrapOne<Num>(x).put(y)` failed with
// "Method 'put' parameter 1 expects Item but got Num".

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Two<A, B> {
    private A a;
    private B b;
    public constructor(A a, B b) {
        this.a = a;
        this.b = b;
    }
    public function getA(): A { return this.a; }
    public function getB(): B { return this.b; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
    public function put(T v): void { this.v = v; }
}

class M {
    public constructor() {}
    public function <U> wrapAll(U[] items): Bx<U[]> { return new Bx<U[]>(items); }
    public function <Item> wrapOne(Item x): Bx<Item> { return new Bx<Item>(x); }
    public function <Item> pairUp(Item x, Item[] xs): Two<Item, Item[]> {
        return new Two<Item, Item[]>(x, xs);
    }
}

function <Item> wrapF(Item x): Bx<Item> {
    return new Bx<Item>(x);
}

M m = new M();
Num[] a = new Num[1];
a[0] = new Num(1);

m.wrapOne<Num>(new Num(2)).put(new Num(3));
Bx<Num> one = m.wrapOne<Num>(new Num(4));
print(one.get().v);
Two<Num, Num[]> t = m.pairUp<Num>(new Num(5), a);
print(t.getB()[0].v);
wrapF<Num>(new Num(6)).put(new Num(7));
Bx<Num[]> all = m.wrapAll<Num>(a);
print(all.get().length);

// Expected output:
// 4
// 1
// 1
