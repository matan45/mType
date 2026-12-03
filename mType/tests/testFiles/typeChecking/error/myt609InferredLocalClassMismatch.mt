// MYT-609: a type-inferred object local keeps its class: storing a Tag into
// a local inferred as Num is rejected.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

function f(): void {
    d = new Num(4);
    d = new Tag();
}

f();
