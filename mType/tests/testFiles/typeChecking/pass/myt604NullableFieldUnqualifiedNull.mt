// MYT-604 (3): `n = null` inside a method writes the nullable field `Num? n`.
// It was validated against the same-named non-nullable global `Num n` and
// rejected ("Cannot assign null to non-nullable type 'Num'").

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Num n = new Num(5);

class Holder {
    public Num? n;
    public constructor() { this.n = new Num(1); }
    public function clear(): void { n = null; }
    public function isEmpty(): bool { return this.n == null; }
}

Holder h = new Holder();
h.clear();
print(h.isEmpty());
print(n.v);

// Expected output:
// true
// 5
