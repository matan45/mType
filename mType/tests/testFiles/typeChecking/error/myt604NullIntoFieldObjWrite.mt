// MYT-604 (1): a literal null stored through obj.f into a field not declared
// `?`. FieldStoreCheck accepted null for every object field.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Holder {
    public Num n;
    public constructor() { this.n = new Num(1); }
}

Holder h = new Holder();
h.n = null;
