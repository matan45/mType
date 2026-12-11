// MYT-607: a method inherited from a generic base satisfies an interface
// through swapped type parameters. Leaf's `first` is declared by Pair2<X, Y>
// as returning X; Leaf extends Swap<Num, Tag>, and Swap<A, B> extends
// Pair2<B, A>, so seen from Leaf, X is Tag and `first` fits Firsts<Tag>.
// The implements-check gets that scope from SupertypeProjector.
class Num { public int v; public constructor(int v) { this.v = v; } }
class Tag { public string label; public constructor(string label) { this.label = label; } }

interface Firsts<T> {
    function first(): T;
}

class Pair2<X, Y> {
    public X x;
    public Y y;
    public constructor(X x, Y y) { this.x = x; this.y = y; }
    public function first(): X { return this.x; }
}

class Swap<A, B> extends Pair2<B, A> {
    public constructor(B b, A a) : super(b, a) {}
}

class Leaf extends Swap<Num, Tag> implements Firsts<Tag> {
    public constructor() : super(new Tag("t"), new Num(1)) {}
}

Firsts<Tag> f = new Leaf();
print(f.first().label);

// Expected output:
// t
