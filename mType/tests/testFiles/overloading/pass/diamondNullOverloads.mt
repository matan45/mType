// MYT-752: new Box<>(null) is a Box<A?>, which tells the overloads of
// nullableTypeArgumentOverloads.mt apart as new Box<A?>(null) does.
class A { public constructor() { } }
class Box<T> { public T v; public constructor(T v) { this.v = v; } }
class Two<T> { public Box<T> a; public Box<T> b; public constructor(Box<T> a, Box<T> b) { this.a = a; this.b = b; } }
class K {
    public constructor(Box<A> x) { print("new Box<A>"); }
    public constructor(Box<A?> x) { print("new Box<A?>"); }
    public function f(Box<A> x): string { return "Box<A>"; }
    public function f(Box<A?> x): string { return "Box<A?>"; }
}
function g(Box<A> x): string { return "Box<A>"; }
function g(Box<A?> x): string { return "Box<A?>"; }
function h(Two<A> x): string { return "Two<A>"; }
function h(Two<A?> x): string { return "Two<A?>"; }
function none(): A? { return null; }

bool yes = true;
A a = new A();
K k = new K(new Box<>(a));
k = new K(new Box<>(null));
k = new K(yes ? new Box<>(null) : new Box<>(a));
print(k.f(new Box<>(a)) + " " + k.f(new Box<>(null)) + " " + k.f(new Box<>(none())));
print(g(new Box<>(a)) + " " + g(new Box<>(null)) + " " + g(yes ? new Box<>(a) : new Box<>(none())));
print(h(new Two<>(new Box<>(a), new Box<>(a))) + " " + h(new Two<>(new Box<>(a), new Box<>(null))));
