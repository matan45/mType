// MYT-630 item 1: the explicit type argument of a call through an interface
// binds by position to the method that runs. An implementation that names its
// type parameter differently (`<A>` for the interface's `<T>`) sees it; it
// failed with "Type parameter 'A' is not bound in this context". A loop
// mixes both implementations at one call site (inline caches, JIT).
import * from "../../lib/primitives/Int.mt";

interface Checker {
    function <T> isA(Object value): bool;
}
class Renamed implements Checker {
    public constructor() { }
    public function <A> isA(Object value): bool { return value isClassOf A; }
}
class Same implements Checker {
    public constructor() { }
    public function <T> isA(Object value): bool { return value isClassOf T; }
}
class Dog { public constructor() { } }

Checker c = new Renamed();
print(c.isA<Int>(new Int(1)));
print(c.isA<Dog>(new Int(1)));
Checker s = new Same();
print(s.isA<Dog>(new Dog()));

int hits = 0;
for (int i = 0; i < 2000; i = i + 1) {
    Checker k = c;
    if (i % 2 == 0) {
        k = s;
    }
    if (k.isA<Dog>(new Dog())) {
        hits = hits + 1;
    }
    if (k.isA<Int>(new Dog())) {
        hits = hits + 1000;
    }
}
print(hits);

// Expected output:
// true
// false
// true
// 2000
