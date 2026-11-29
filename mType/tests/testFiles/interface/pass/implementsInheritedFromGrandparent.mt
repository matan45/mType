// MYT-594: a method inherited from a GRANDPARENT satisfies the interface, with
// the type parameter renamed at every level. Base<A> declares first(): A,
// Mid<B> extends Base<B>, Leaf<C> extends Mid<C>. Seen from Leaf, the method is
// first(): C, which matches Firsty<C>. The check composes the substitution
// through each `extends` link (A -> B -> C).

import * from "../../lib/primitives/Int.mt";

interface Firsty<T> {
    function first(): T;
    function label(): string;
}

class Base<A> {
    private A item;
    public constructor(A item) { this.item = item; }
    public function first(): A { return this.item; }
}

class Mid<B> extends Base<B> {
    public constructor(B item) : super(item) {}
}

class Leaf<C> extends Mid<C> implements Firsty<C> {
    public constructor(C item) : super(item) {}
    public function label(): string { return "leaf"; }
}

Firsty<Int> f = new Leaf<Int>(new Int(42));
Int v = f.first();
print(v.getValue());
print(f.label());

// Expected output:
// 42
// leaf
