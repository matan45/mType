// MYT-600: explicit type arguments at a instance method call whose nested list closes
// with `>>` right before a ',' (`pairOf<One<One<Num>>, Num>`). The split `>>`
// left one '>' pending, and the ',' was read as part of the inner list, so the
// call got one type argument instead of two.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class One<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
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

class Maker {
    public constructor() {}
    public function <A, B> pairOf(A a, B b): Two<A, B> {
        return new Two<A, B>(a, b);
    }
}

Maker m = new Maker();
One<One<Num>> inner = new One<One<Num>>(new One<Num>(new Num(1)));
Two<One<One<Num>>, Num> t = m.pairOf<One<One<Num>>, Num>(inner, new Num(2));
print(t.getA().get().get().v);
print(t.getB().v);

// Expected output:
// 1
// 2
