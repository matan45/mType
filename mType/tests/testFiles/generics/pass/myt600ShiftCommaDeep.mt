// MYT-600: `>>>>` (lexed as two `>>` tokens) and a spaced `> >` (merged into
// one `>>` by the lexer) before a ',' in call-site type arguments.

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

function <A, B> pairOf(A a, B b): Two<A, B> {
    return new Two<A, B>(a, b);
}

One<One<One<One<Num>>>> deep = new One<One<One<One<Num>>>>(
    new One<One<One<Num>>>(new One<One<Num>>(new One<Num>(new Num(9)))));
Two<One<One<One<One<Num>>>>, Num> t = pairOf<One<One<One<One<Num>>>>, Num>(deep, new Num(4));
print(t.getA().get().get().get().get().v);
print(t.getB().v);

One<One<Num>> inner = new One<One<Num>>(new One<Num>(new Num(1)));
Two<One<One<Num> >, Num> s = pairOf<One<One<Num> >, Num>(inner, new Num(2));
print(s.getB().v);

// Expected output:
// 9
// 4
// 2
