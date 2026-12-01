// MYT-604 (2): constructor parameters were untyped (VOID), so `this.m = x`
// with a Tag parameter and a Num field was never checked.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Holder {
    public Num m;
    public constructor(Tag x) { this.m = x; }
}

Holder h = new Holder(new Tag());
