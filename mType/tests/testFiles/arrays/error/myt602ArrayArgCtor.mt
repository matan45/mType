// MYT-602 (1): an array constructor parameter has no class name, so its
// check fell into the primitive branch, where any array matched.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Holder {
    public int n;
    public constructor(Num[] a) { this.n = a.length; }
}

Tag[] t = new Tag[2];
Holder h = new Holder(t);
print(h.n);
