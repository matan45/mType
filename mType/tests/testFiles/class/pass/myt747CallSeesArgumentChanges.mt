// MYT-747: a call on a value object keeps what its arguments change, wherever
// the value object lives, and the receiver is evaluated once.
import { Int } from "../../lib/primitives/Int.mt";

value class V {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function bump(int n): int { this.x = this.x + n; return this.x * 100 + this.y; }
    public function sum(int n): int { return this.x * 100 + this.y; }
    public function toS(): string { return "(" + this.x + "," + this.y + ")"; }
}

value class O {
    public V a;
    public int k;
    public constructor(V a, int k) { this.a = a; this.k = k; }
}
class H {
    public V v = new V(1, 0);
    public O o = new O(new V(1, 0), 0);
    public static V s = new V(1, 0);
    public constructor() { }
    public function own(): string {
        string r = "" + this.v.bump(this.v.y = 3) + this.v.toS() + this.v.sum(this.v.y = 9);
        r += " " + v.bump(v.y = 4) + v.toS() + " " + s.bump(s.y = 3) + s.toS();
        this.o.a.bump(o.k = 77);
        return r + " " + this.o.a.bump(this.o.a.y = 3) + o.a.toS() + o.k;
    }
}
interface Run { function run(): int; }

int calls = 0;
H shared = new H();
function next(): H { calls++; return shared; }
V[] items = [new V(1, 0), new V(1, 0)];
function at(int i): int { calls = calls + 10; return i; }

function locals(): string {
    V v = new V(1, 0);
    string r = "" + v.bump(v.y = 3) + v.toS() + v.sum(v.y = 9) + v.toS();
    v.bump(v.bump(1));
    r += v.toS();
    v.bump((v = new V(50, 60)).y);
    r += v.toS();
    V captured = new V(1, 0);
    Run swap = () -> { captured = new V(8, 8); return 1; };
    captured.bump(swap.run());
    return r + captured.toS();
}

function nullable(): string {
    V? m = new V(1, 0);
    string r = "" + m?.bump((m = new V(5, 5)) == null ? 1 : 2) + m?.toS();
    V? none = null;
    r += " " + none?.bump(calls = 99);
    if (m != null) { m.bump(m.y = 3); r += " " + m.toS(); }
    return r;
}

function places(): string {
    H h = new H();
    string r = "" + h.v.bump(h.v.y = 3) + h.v.toS() + h.o.a.bump(h.o.k = 5) + h.o.a.toS() + h.o.k;
    H::s.bump(H::s.y = 6);
    r += H::s.toS();
    calls = 0;
    r += " " + next().v.bump(shared.v.y = 40) + shared.v.toS() + calls;
    r += " " + next().v.sum(shared.v.y = 42) + "/" + calls;
    calls = 0;
    r += " " + items[at(1)].bump(items[1].y = 7) + items[1].toS() + calls;
    O[] os = [new O(new V(1, 0), 0)];
    r += " " + os[0].a.bump(os[0].k = 4) + os[0].a.toS() + os[0].k;
    return r;
}

print(shared.own());
print(locals());
print(nullable());
print(places());
int total = 0;
for (int i = 0; i < 2000; i++) {
    V u = new V(i, i);
    u.bump(u.y = i * 2);
    H::s.bump(H::s.y = 1);
    total += u.x + u.y;
}
print(total);
