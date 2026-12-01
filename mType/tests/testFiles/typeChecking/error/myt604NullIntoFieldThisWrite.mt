// MYT-604 (1): `this.n = null` into a field not declared `?`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Holder {
    public Num n;
    public constructor() { this.n = new Num(1); }
    public function clear(): void { this.n = null; }
}

Holder h = new Holder();
h.clear();
