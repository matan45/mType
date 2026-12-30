// A method a class inherits names the type parameters of the class that
// declares it. They were read from the object by name: another name was unbound,
// and the same name meant the subclass's own parameter.
import * from "../../lib/exceptions/Exception.mt";

class Va { public int va; public constructor(int a) { this.va = a; } }
class Vb extends Va { public constructor(int a) : super(a) { } }
class Vc { public constructor() { } }
class Bag<T> { public constructor() { } }
interface Test { function run(Object o): bool; }

class Pair<T, U> {
    public T first;
    public Object made;
    public constructor(T first) { this.first = first; this.made = new Bag<U>(); }
    public function set(T x): void { this.first = x; }
    public function isT(Object o): bool { return o isClassOf T; }
    public function isBag(Object o): bool { return o isClassOf Bag<U>; }
    public function bag(): Object { return new Bag<T>(); }
    public function test(): Test { return o -> o isClassOf T; }
    public function <T2> both(Object o): bool { return o isClassOf T || o isClassOf Bag<T2>; }
    public function cast(Object o): T { return (T) o; }
    public function hits(Object o, int n): int {
        int c = 0;
        for (int i = 0; i < n; i++) { if (o isClassOf U) { c++; } }
        return c;
    }
}

// Other names, the same names swapped, a longer type, no parameters, two levels.
class Renamed<A, B> extends Pair<B, A> { public constructor(B b) : super(b) { } }
class Swapped<T, U> extends Pair<U, T> {
    public constructor(U u) : super(u) { }
    public function isOwnT(Object o): bool { return o isClassOf T; }
}
class Nested<T> extends Pair<Bag<T>, T> { public constructor(Bag<T> b) : super(b) { } }
class Fixed extends Pair<Vb, Vc> { public constructor(Vb b) : super(b) { } }
class Deep<U> extends Swapped<U, Vb> { public constructor(Vb b) : super(b) { } }

function show(string name, Pair<Vb, Vc> p): void {
    print(name + " " + p.isT(new Vb(1)) + " " + p.isT(new Vc()) + " " + p.isBag(new Bag<Vc>()) + " " + p.isBag(new Bag<Vb>()));
    print((p.bag() isClassOf Bag<Vb>) + " " + (p.made isClassOf Bag<Vc>) + " " + (p.made isClassOf Bag<Vb>));
    print(p.test().run(new Vb(1)) + " " + p.test().run(new Vc()) + " " + p.both<Va>(new Bag<Va>()) + " " + p.both<Va>(new Vc()));
    print(p.cast(new Vb(4)).va + " " + p.hits(new Vc(), 3000) + " " + p.hits(new Vb(1), 3000));
    try { p.cast(new Vc()); print("cast"); } catch (Exception e) { print("no cast"); }
}

show("pair", new Pair<Vb, Vc>(new Vb(1)));
show("renamed", new Renamed<Vc, Vb>(new Vb(1)));
show("swapped", new Swapped<Vc, Vb>(new Vb(1)));
show("fixed", new Fixed(new Vb(1)));
show("deep", new Deep<Vc>(new Vb(1)));

Swapped<Vc, Vb> swapped = new Swapped<Vc, Vb>(new Vb(1));
swapped.set(new Vb(2));
print(swapped.first.va + " " + swapped.isOwnT(new Vc()) + " " + swapped.isOwnT(new Vb(1)));
Nested<Vb> nested = new Nested<Vb>(new Bag<Vb>());
nested.set(new Bag<Vb>());
print(nested.isT(new Bag<Vb>()) + " " + nested.isT(new Bag<Vc>()) + " " + (nested.bag() isClassOf Bag<Bag<Vb>>));
