// MYT-603 (3): a method returning a bare `T?` is typed by its type argument.
// `m.find<Num>(...)` used to be left untyped (the substitution skipped
// "T?" on purpose), so mismatches went unchecked. It is now `Num`, still
// nullable: it fits a `Num?` local and is narrowed by a null check.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Finder {
    public constructor() {}

    public function <T> find(T x, bool hit): T? {
        if (hit) {
            return x;
        }
        return null;
    }
}

Finder m = new Finder();
Num? a = m.find<Num>(new Num(3), true);
if (a != null) {
    print(a.v);
}
Num? b = m.find<Num>(new Num(4), false);
if (b == null) {
    print("none");
}

// Expected output:
// 3
// none
