// MYT-599: the array stored in a `Bx<Num[]>` is reachable through the T-typed
// getter: index into the result, read `.length`, and see writes made through
// an element alias in the original array.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

Num[] a = [new Num(1), new Num(2), new Num(3)];
Bx<Num[]> b = new Bx<Num[]>(a);
print(b.get()[0].v);
print(b.get().length);
Num second = b.get()[1];
second.v = 20;
print(a[1].v);

// Expected output:
// 1
// 3
// 20
