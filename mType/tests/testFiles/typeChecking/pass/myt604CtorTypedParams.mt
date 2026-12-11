// MYT-604 (2): constructor parameters are typed locals now (they were
// declared VOID with no class). Matching auto-binding, field writes from
// parameters, member access, arithmetic and a nullable parameter stored into
// a nullable field all keep working.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Pair {
    public Num n;
    public Num? spare;
    public int total;
    public string label;
    public constructor(Num n, Num? spare, int extra, string label) {
        this.spare = spare;
        this.total = n.v + extra;
        this.label = label + "!";
    }
}

Pair p = new Pair(new Num(4), null, 3, "pair");
print(p.n.v);
print(p.spare == null);
print(p.total);
print(p.label);

// Expected output:
// 4
// true
// 7
// pair!
