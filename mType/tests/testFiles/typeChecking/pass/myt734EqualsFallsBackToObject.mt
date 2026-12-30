// MYT-734 follow-up: a class with its own equals(P) still has Object's
// equals(Object), as in Java. An argument that equals(P) cannot take by its
// static type goes to Object's: equals(P) answers when the value is a P, and
// anything else is not equal. Direct, this., bare, super. and primitive
// receivers; each also in a loop long enough for compiled code.
import * from "../../lib/primitives/Int.mt";

class P {
    public int x;
    public constructor(int x) { this.x = x; }
    public function equals(P o): bool { return this.x == o.x; }
    public function bare(Object o): bool { return equals(o); }
    public function own(Object o): bool { return this.equals(o); }
}
class Q extends P {
    public constructor(int x) : super(x) { }
    public function parent(Object o): bool { return super.equals(o); }
}
class W<T> {
    public constructor() { }
    public function equals(T o): bool { return true; }
}

function run(int n): void {
    Object same = new P(1);
    Object other = new P(2);
    Object box = new Int(1);
    Object? none = null;
    P p = new P(1);
    Q q = new Q(1);
    Int one = new Int(1);
    int raw = 1;
    W<Int> w = new W<Int>();
    int yes = 0;
    int no = 0;
    for (int i = 0; i < n; i++) {
        if (p.equals(same) && q.equals(same) && p.bare(same) && p.own(same) && q.parent(same)) { yes++; }
        if (one.equals(box) && raw.equals(box) && w.equals(box) && p.equals(q)) { yes++; }
        if (p.equals(other) || p.equals(box) || p.equals(new Int(1)) || p.equals(none) || p.equals(new int[1])) { no++; }
        if (p.bare(box) || p.own(box) || q.parent(box) || one.equals(same) || one.equals(none)) { no++; }
        if (raw.equals(same) || w.equals(same)) { no++; }
    }
    print(yes + " " + no);
}
run(1);
run(5000);

// Expected output:
// 2 0
// 10000 0
