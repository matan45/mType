// MYT-599: an object built with `new Bx<Num[]>` carries the reified type
// `Bx<Num[]>`, so it is a `Bx<Num[]>` and not a `Bx<Num>`. Before the fix the
// parser dropped the `[]` and the answers were reversed.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

Num[] a = new Num[1];
Bx<Num[]> b = new Bx<Num[]>(a);
print(b isClassOf Bx<Num[]>);
print(b isClassOf Bx<Num>);

// Expected output:
// true
// false
