// MYT-752: inside generic code, `equals(T other)` called with something that is
// no T means Object's equals, as it does outside. What runs is decided by the
// value: equals(T) for one that is a T after all.
class Named {
    public int v;
    public constructor(int v) { this.v = v; }
}
class Pear { public constructor() { } }
class Bin<T extends Named> {
    public int id;
    public constructor(int id) { this.id = id; }
    public function equals(T other): bool { return other.v == this.id; }
    @Override public function hashCode(): int { return this.id; }
    public function own(Object other): bool { return this.equals(other) || equals(other); }
}
class Two<U extends Named, V> {
    public constructor() { }
    public function object(Bin<U> bin, Object other): bool { return bin.equals(other); }
    public function parameter(Bin<U> bin, V other): bool { return bin.equals(other); }
    public function bound(Bin<U> bin, U other): bool { return bin.equals(other); }
    public function concrete(Bin<Named> bin, V other): bool { return bin.equals(other); }
}
function <W extends Named> inFunction(Bin<W> bin, Object other): bool { return bin.equals(other); }

Bin<Named> bin = new Bin<Named>(3);
Two<Named, Pear> pears = new Two<Named, Pear>();
Two<Named, Named> names = new Two<Named, Named>();
Named three = new Named(3);
for (int i = 0; i < 3000; i++) {
    string line = "" + pears.object(bin, three) + pears.object(bin, new Named(4)) + pears.object(bin, new Pear()) +
                  " " + pears.parameter(bin, new Pear()) + names.parameter(bin, three) +
                  " " + pears.bound(bin, three) + pears.concrete(bin, new Pear()) + names.concrete(bin, three) +
                  " " + inFunction<Named>(bin, three) + inFunction<Named>(bin, new Pear()) +
                  " " + bin.own(three) + bin.own(new Pear());
    if (i % 2999 == 0) { print(line); }
}
