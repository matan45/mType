// MYT-750: a call through an interface, or on a type parameter bounded by one,
// runs the overload with the types of the interface method. It ran the first
// overload with as many parameters: f(int) received a string.
interface F { function f(string x): string; }
class C implements F {
    public constructor() { }
    public function f(int x): string { return "int"; }
    @Override public function f(string x): string { return "string"; }
}
class D extends C {
    public constructor() : super() { }
    @Override public function f(int x): string { return "D int"; }
}
interface Sink<T> { function put(T x): string; }
class A { public constructor() { } }
class P extends A { public constructor() : super() { } }
interface ASink extends Sink<A> { @Override function put(A x): string; }
class X implements ASink {
    public constructor() { }
    public function put(P x): string { return "P"; }
    @Override public function put(A x): string { return "A"; }
}
function <T extends F> viaT(T x): string { return x.f("a"); }
function hot(F f): int {
    int right = 0;
    for (int i = 0; i < 3000; i++) { if (f.f("a") == "string") { right++; } }
    return right;
}

F c = new C();
F d = new D();
print(c.f("a") + ", " + d.f("a") + ", " + viaT<C>(new C()) + ", " + viaT<D>(new D()));
print(hot(c) + " " + hot(d));
Sink<A> sink = new X();
ASink aSink = new X();
print(sink.put(new P()) + " " + aSink.put(new P()) + " " + new X().put(new P()));

// Expected output:
// string, string, string, string
// 3000 3000
// A A P
