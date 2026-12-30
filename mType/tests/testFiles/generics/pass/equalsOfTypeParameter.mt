// `equals(T other)` called through Object runs only for what the receiver binds
// T to (or T's bound), and T may have the name of a class: Crate's Apple is not
// the class Apple. For anything else Object's equals answers.
class Apple {
    public int g;
    public constructor(int g) { this.g = g; }
}
class Pear {
    public int p;
    public constructor(int p) { this.p = p; }
}
class Crate<Apple> {
    public constructor() { }
    public function equals(Apple other): bool { return true; }
}
class Named {
    public string tag = "n";
    public int v;
    public constructor(int v) { this.v = v; }
}
class Bin<T extends Named> {
    public int id;
    public constructor(int id) { this.id = id; }
    public function equals(T other): bool { return other.v == this.id; }
    public function hashCode(): int { return this.id; }
}
// Its own T is not Bin's: Bin's is U.
class SubBin<T, U extends Named> extends Bin<U> {
    public constructor(int id) : super(id) { }
    public function equals(Object other): bool { return super.equals(other); }
    public function hashCode(): int { return this.id; }
}
interface Tagged { function tag(): int; }
class Label {
    public constructor() { }
    public function equals(Tagged other): bool { return other.tag() == 1; }
}
class One implements Tagged {
    public constructor() { }
    public function tag(): int { return 1; }
}

function count(Object a, Object b, int n): int {
    int c = 0;
    for (int i = 0; i < n; i++) { if (a.equals(b)) { c++; } }
    return c;
}

for (int r = 0; r < 2; r++) {
    int n = 2 + r * 2000;
    Object crate = new Crate<Pear>();
    print("crate " + count(crate, new Pear(1), n) + " " + count(crate, new Apple(1), n) + " " + count(crate, new int[1], n));
    Object bin = new Bin<Named>(3);
    print("bin " + count(bin, new Named(3), n) + " " + count(bin, new Named(4), n) + " " + count(bin, new Pear(3), n));
    Object sub = new SubBin<Pear, Named>(3);
    print("sub " + count(sub, new Named(3), n) + " " + count(sub, new Pear(3), n) + " " + count(sub, new int[1], n));
    Object label = new Label();
    print("label " + count(label, new One(), n) + " " + count(label, new Pear(1), n) + " " + count(label, new int[1], n));
}
Crate<Pear> known = new Crate<Pear>();
print("known " + known.equals(new Pear(1)));
