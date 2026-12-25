// MYT-750: equals(T) of Base<A> and equals(T) of Kid<P> are two overloads. The
// first was lost: k.equals(new A()) answered for Kid's.
class A { public constructor() { } }
class P { public constructor() { } }
class Base<T> { public constructor() { } public function equals(T o): bool { return true; } }
class Kid<T> extends Base<A> { public constructor() : super() { } public function equals(T o): bool { return false; } }
Kid<P> k = new Kid<P>();
Base<A> b = k;
print(k.equals(new P()) + " " + k.equals(new A()) + " " + b.equals(new A()));

// Expected output:
// false true true
