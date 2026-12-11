// MYT-604 (3): an unqualified write inside a method is still checked against
// the field it stores to, not the same-named global: a Num into the `Tag n`
// field is rejected even though the global `n` is a Num.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

Num n = new Num(1);

class Holder {
    public Tag n;
    public constructor() { this.n = new Tag(); }
    public function set(): void { n = new Num(2); }
}

Holder h = new Holder();
h.set();
