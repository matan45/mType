// MYT-603 (1): interface receivers had no typing at all (only classes were
// looked up), so `Tag t = h.hold()` on a Holder<Num> compiled.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

interface Holder<H> {
    function hold(): H;
}

interface NamedHolder<N> extends Holder<N> {
    function name(): string;
}

class NumHolder implements NamedHolder<Num> {
    public constructor() {}
    public function hold(): Num { return new Num(6); }
    public function name(): string { return "num"; }
}

Holder<Num> h = new NumHolder();
Tag t = h.hold();
