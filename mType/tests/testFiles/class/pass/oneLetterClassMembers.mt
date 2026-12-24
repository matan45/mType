// A class or an interface may have a name of one letter. It was taken for a type
// parameter: the type of a method's result was not known, so its members had
// none either, and a lambda for a Fn<P> did not know what it takes.
interface Fn<T> { function ap(T v): float; }
interface I { function at(): int; }

class P implements I {
    public float f = 1.5;
    public constructor() { }
    public function me(string w): P { return this; }
    public function at(): int { return 3; }
    public function i(): I { return this; }
    public static function make(): P { return new P(); }
}
class W {
    public P[] all;
    public constructor(P[] all) { this.all = all; }
    public function get(): P[] { return this.all; }
    public function first(): P { return this.get()[0]; }
}
class Box<V> {
    public V value;
    public constructor(V value) { this.value = value; }
    public function get(): V { return this.value; }
}
function apply(Fn<P> f): float { return f.ap(new P()); }

P p = new P();
print(p.me("a").f + 3);
p.me("b").f += 3;
print(p.f);
print(P::make().f + 1);
print(p.i().at() + 1);
W w = new W([p, new P()]);
print(w.get()[1].f + 3);
print(w.first().me("c").f * 2);
print(apply(q -> q.f + 3));
Box<P> box = new Box<P>(p);
print(box.get().me("d").f + 1);

float sum = 0.0;
for (int i = 0; i < 1500; i++) { sum += p.me("e").f + 1; }
print(sum);

// Expected output:
// 4.5
// 4.5
// 2.5
// 4
// 4.5
// 9
// 4.5
// 5.5
// 8250
