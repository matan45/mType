// MYT-603 (1): an interface method whose return type mentions the interface's
// type parameter is typed through the receiver, also when it is inherited
// from an extended interface and for the standard List.

import * from "../../lib/collections/ArrayList.mt";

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
Num a = h.hold();
NamedHolder<Num> named = new NumHolder();
Num b = named.hold();
List<Num> list = new ArrayList<Num>();
list.add(new Num(1));
Num c = list.get(0);
print(a.v + b.v + c.v);
print(named.name());

// Expected output:
// 13
// num
