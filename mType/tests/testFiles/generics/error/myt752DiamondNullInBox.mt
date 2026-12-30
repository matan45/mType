// MYT-752: a Two<A> holds two Box<A>, and neither of them takes a null.
class A { public constructor() { } }
class Box<T> { public T v; public constructor(T v) { this.v = v; } }
class Two<T> { public Box<T> a; public Box<T> b; public constructor(Box<T> a, Box<T> b) { this.a = a; this.b = b; } }
function take(Two<A> two): void { }
take(new Two<>(new Box<>(new A()), new Box<>(null)));
