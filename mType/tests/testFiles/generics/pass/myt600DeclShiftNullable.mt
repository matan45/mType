// MYT-600: in `Bx<Bx<Num>>?`, the `?` after the split `>>` makes the outer
// type nullable. TypeParser used to apply it to the inner `Bx<Num>`, so
// `Bx<Bx<Num>>? x = null` was rejected as a non-nullable declaration.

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

Bx<Bx<Num>>? x = null;
print(x == null);
x = new Bx<Bx<Num>>(new Bx<Num>(new Num(5)));
print(x != null);

// Expected output:
// true
// true
