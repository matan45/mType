// MYT-604 (1): an unqualified `n = null` inside a method writes the field,
// which is not declared `?`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Holder {
    public Num n;
    public constructor() { this.n = new Num(1); }
    public function clear(): void { n = null; }
}

Holder h = new Holder();
h.clear();
