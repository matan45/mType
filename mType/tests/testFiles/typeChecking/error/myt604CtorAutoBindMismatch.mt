// MYT-604 (2): a constructor parameter auto-binds to the same-named field
// before super() runs. A Tag parameter bound to a Num field was unchecked.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Holder {
    public Num n;
    public constructor(Tag n) {}
}

Holder h = new Holder(new Tag());
