// MYT-753: type arguments of a call through super, and of a call of an own
// method by its bare name (they were dropped: R was not bound at run time).
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";
import { ArrayList } from "../../lib/collections/ArrayList.mt";

class P<T> {
    public T v;
    public constructor(T v) { this.v = v; }
    public function <R> id(R x): R { return x; }
    public function <R> make(): Object { return new ArrayList<R>(); }
    public function <A, B> two(A a, B b): string { return "" + a + b; }
    public function <R> tag(Object o): string { return "" + (o isClassOf R) + (this.v isClassOf T); }
    public function own(Object o): string { return tag<Int>(o) + tag<String>(o); }
}
class K extends P<Int> {
    public constructor() : super(new Int(1)) { }
    @Override public function <R> id(R x): R { return super.id<R>(x); }
    @Override public function <R> make(): Object { return super.make<R>(); }
    public function go(): string {
        return super.two<Int, String>(new Int(1), new String("s")) + super.id<Int>(new Int(4)) +
               (super.make<Int>() isClassOf ArrayList<Int>) + (super.make<Int>() isClassOf ArrayList<String>) +
               (this.make<String>() isClassOf ArrayList<String>) + super.tag<String>(new String("z"));
    }
}
K k = new K();
for (int i = 0; i < 300; i++) {
    string r = k.go() + k.id<String>(new String("q")) + k.own(new Int(3));
    if (i % 299 == 0) { print(r); }
}
