// MYT-750: Leaf's own T is not the T of Bag. A call names the class that
// declares the method, so put(T) of Leaf runs for what Leaf<P> binds T to, and
// put(T) of Bag, called through a Bag<A>, runs Leaf's put(A).
class A { public constructor() { } }
class P extends A { public constructor() : super() { } }
class Bag<T> { public constructor() { } public function put(T x): string { return "bag"; } }
class Mid<V> extends Bag<V> {
    public constructor() : super() { }
    @Override public function put(V x): string { return "mid"; }
}
class Leaf<T> extends Mid<A> {
    public constructor() : super() { }
    @Override public function put(A x): string { return "A"; }
    public function put(T x): string { return "leaf"; }
    public function own(T x): string { return this.put(x) + " " + put(x); }
    public function up(A x): string { return super.put(x); }
}
class Low extends Leaf<P> {
    public constructor() : super() { }
    @Override public function put(A x): string { return "low A"; }
    @Override public function put(P x): string { return "low P"; }
}

Leaf<P> leaf = new Leaf<P>();
Bag<A> bag = leaf;
Mid<A> mid = leaf;
print(leaf.put(new P()) + ", " + leaf.put(new A()) + ", " + bag.put(new P()) + ", " + mid.put(new P()));
print(leaf.own(new P()) + " " + leaf.up(new P()));
Leaf<P> low = new Low();
Bag<A> lowBag = low;
print(low.put(new P()) + ", " + low.put(new A()) + ", " + lowBag.put(new P()));
int right = 0;
for (int i = 0; i < 3000; i++) {
    if (leaf.put(new P()) == "leaf") { right++; }
    if (lowBag.put(new P()) == "low A") { right++; }
}
print(right);

// Expected output:
// leaf, A, A, A
// leaf leaf mid
// low P, low A, low A
// 6000
