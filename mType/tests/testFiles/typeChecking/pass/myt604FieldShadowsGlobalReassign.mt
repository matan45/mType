// MYT-604 (3): an unqualified write inside a method stores into the field of
// that name, but validation used a same-named global instead: with a global
// `Tag n`, `n = new Num(2)` into the `Num n` field was rejected with
// "cannot assign Num to Tag". Validation now follows the store.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

Tag n = new Tag();

class Holder {
    public Num n;
    public constructor() { this.n = new Num(1); }
    public function bump(): void { n = new Num(this.n.v + 1); }
    public function value(): int { return this.n.v; }
}

Holder h = new Holder();
h.bump();
h.bump();
print(h.value());
print(n isClassOf Tag);

// Expected output:
// 3
// true
