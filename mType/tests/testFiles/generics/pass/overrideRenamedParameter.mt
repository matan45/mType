// Each class names its type parameter as it likes. put(V) of Mid<V> overrides
// put(T) of Bag<T>, also for an object of a class below Mid that only declares
// another overload: that call used to run put(T), or, where that is abstract,
// the program from its start.
class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Box<X> { public constructor() { } }

class Bag<T> {
    public constructor() { }
    public function put(T x): string { return "Bag T"; }
    public function put(int x): string { return "Bag int"; }
    public function twice(T x): string { return this.put(x) + ", " + put(x); }
    public function <R> map(Box<R> box, T x): string { return "Bag map T"; }
    public function <R> map(Box<R> box, int x): string { return "Bag map int"; }
}
class Mid<V> extends Bag<V> {
    public constructor() : super() { }
    @Override
    public function put(V x): string { return "Mid V"; }
    public function parent(V x): string { return super.put(x); }
    @Override
    public function <Q> map(Box<Q> box, V x): string { return "Mid map V"; }
}
class Leaf extends Mid<Apple> {
    public constructor() : super() { }
    @Override
    public function put(int x): string { return "Leaf int"; }
    @Override
    public function <Z> map(Box<Z> box, int x): string { return "Leaf map int"; }
}
class Low<W> extends Mid<W> {
    public constructor() : super() { }
    @Override
    public function put(int x): string { return "Low int"; }
}
class Last extends Low<Pear> {
    public constructor() : super() { }
    @Override
    public function put(Pear x): string { return "Last Pear"; }
}

Bag<Apple> bag = new Leaf();
print(bag.put(new Apple()) + ", " + bag.put(3) + ", " + bag.twice(new Apple()));
Mid<Apple> mid = new Leaf();
print(mid.put(new Apple()) + ", " + mid.put(3) + ", " + mid.parent(new Apple()));
print(new Leaf().put(new Apple()) + ", " + new Leaf().put(3));
bag = new Low<Apple>();
print(bag.put(new Apple()) + ", " + bag.put(3));
Bag<Pear> pears = new Last();
print(pears.put(new Pear()) + ", " + pears.put(3) + ", " + pears.twice(new Pear()));
bag = new Leaf();
print(bag.map<Pear>(new Box<Pear>(), new Apple()) + ", " + bag.map<Pear>(new Box<Pear>(), 3));

// Two type parameters that change places on the way down.
class Pair<A, B> {
    public constructor() { }
    public function first(A x): string { return "Pair A"; }
    public function first(int x): string { return "Pair int"; }
}
class Swap<B, A> extends Pair<B, A> {
    public constructor() : super() { }
    @Override
    public function first(B x): string { return "Swap B"; }
}
class Both extends Swap<Apple, Pear> {
    public constructor() : super() { }
    @Override
    public function first(int x): string { return "Both int"; }
}
Pair<Apple, Pear> pair = new Both();
print(pair.first(new Apple()) + ", " + pair.first(3));

abstract class Shape<T> {
    public constructor() { }
    public abstract function fit(T x): string;
    public abstract function fit(int x): string;
    public function run(T x): string { return this.fit(x) + ", " + fit(3); }
}
abstract class Round<V> extends Shape<V> {
    public constructor() : super() { }
    @Override
    public function fit(V x): string { return "Round V"; }
}
class Disc extends Round<Apple> {
    public constructor() : super() { }
    @Override
    public function fit(int x): string { return "Disc int"; }
}
Shape<Apple> shape = new Disc();
print(shape.fit(new Apple()) + ", " + shape.fit(3) + ", " + shape.run(new Apple()));

// The same call site with objects of several classes, until it is compiled.
Bag<Apple>[] all = [new Bag<Apple>(), new Mid<Apple>(), new Leaf(), new Low<Apple>()];
int overridden = 0;
for (int i = 0; i < 4000; i++) {
    if (all[i % 4].put(new Apple()) == "Mid V") { overridden++; }
    if (all[i % 4].put(i) == "Leaf int") { overridden++; }
}
print(overridden);

// Expected output:
// Mid V, Leaf int, Mid V, Mid V
// Mid V, Leaf int, Bag T
// Mid V, Leaf int
// Mid V, Low int
// Last Pear, Low int, Last Pear, Last Pear
// Mid map V, Leaf map int
// Swap B, Both int
// Round V, Disc int, Round V, Disc int
// 4000
