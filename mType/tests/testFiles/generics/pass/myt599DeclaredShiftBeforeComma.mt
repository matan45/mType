// MYT-599: a declared type whose nested argument list closes with `>>` right
// before a ',' (`Two<One<One<Num>>, Num>`). TypeParser split the `>>` but then
// read the ',' as more arguments of `One`, so the declaration became
// `Two<One<One<Num>, Num>>`. Only base names were compared before MYT-599, so
// this went unnoticed; the declaration-time type-argument check exposed it.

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

One<One<Num>> inner = new One<One<Num>>(new One<Num>(new Num(1)));
Two<One<One<Num>>, Num> t = new Two<One<One<Num>>, Num>(inner, new Num(2));
Num b = t.getB();
print(b.v);
One<One<Num>> a = t.getA();
print(a.get().get().v);

// Wrapped once more, the misparse no longer changes the outer argument count,
// so the declaration-time type-argument check compares the two spellings.
One<Two<One<One<Num>>, Num>> wrapped = new One<Two<One<One<Num>>, Num>>(t);
Two<One<One<Num>>, Num> unwrapped = wrapped.get();
Num again = unwrapped.getB();
print(again.v);

// Expected output:
// 2
// 1
// 2
