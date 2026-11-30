// MYT-600: an array type argument counts as one argument; a two-parameter
// function called with only `<Num[]>` is an arity error.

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

function <A, B> pairOf(A a, B b): Two<A, B> {
    return new Two<A, B>(a, b);
}

Num[] a = new Num[1];
pairOf<Num[]>(a, new Num(2));
