// MYT-604 (2): a nullable constructor parameter is now known to be nullable,
// so dereferencing it without a null check is rejected as in methods.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Holder {
    public int v;
    public constructor(Num? n) { this.v = n.v; }
}

Holder h = new Holder(new Num(1));
