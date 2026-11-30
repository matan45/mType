// MYT-599: an unexpected token inside the type arguments of `new` is a parse
// error. It used to be skipped silently, so `new Bx<123>(...)` became the
// diamond form `Bx<>` and was accepted.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
}

Bx<Num> b = new Bx<123>(new Num(5));
print("unreachable");
