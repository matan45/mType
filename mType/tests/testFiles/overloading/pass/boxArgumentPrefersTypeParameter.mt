// MYT-750: on an L<Int>, T is Int. An Int fits remove(T) as it is; remove(int)
// would unbox it, and add(Object) would take it as a supertype.
import * from "../../lib/primitives/Int.mt";

class L<T> {
    public constructor() { }
    public function remove(int i): string { return "int"; }
    public function remove(T x): string { return "T"; }
    public function add(Object o): string { return "Object"; }
    public function add(T x): string { return "T"; }
    public function inside(T x): string { return this.add(x) + " " + this.remove(x) + " " + add(x); }
}
class M extends L<Int> { public constructor() : super() { } }

L<Int> l = new L<Int>();
Int three = new Int(3);
print(l.remove(three) + " " + l.remove(3) + " " + l.add(three) + ", " + l.inside(three));
M m = new M();
print(m.remove(three) + " " + m.remove(3) + " " + m.add(three));

// Expected output:
// T int T, T T T
// T int T
