// MYT-600: array shapes inside generic arguments: `Bx<T[]>` against
// `Bx<Num[]>`, `Bx<T>[]` against `Bx<Num>[]`, and the return type `Bx<T[]>`
// built from an inferred T.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
    public function put(T v): void { this.v = v; }
}

function <T> unwrapFirst(Bx<T[]> b): T {
    return b.get()[0];
}

function <T> firstBoxed(Bx<T>[] bs): T {
    return bs[0].get();
}

function <T> wrapAll(T[] items): Bx<T[]> {
    return new Bx<T[]>(items);
}

Num[] a = new Num[2];
a[0] = new Num(5);
a[1] = new Num(6);
Num u = unwrapFirst(new Bx<Num[]>(a));
print(u.v);

Bx<Num>[] bs = new Bx<Num>[1];
bs[0] = new Bx<Num>(new Num(8));
Num f = firstBoxed(bs);
print(f.v);

Bx<Num[]> w = wrapAll(a);
print(w.get().length);

// Expected output:
// 5
// 8
// 2
