// MYT-603 (3): `m.find<Num>(...)` returns `T?` with T = Num. It used to be
// untyped, so assigning it to a `Tag` compiled. It is now typed `Num`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Finder {
    public constructor() {}

    public function <T> find(T x): T? {
        return x;
    }
}

Finder m = new Finder();
Tag t = m.find<Num>(new Num(1));
