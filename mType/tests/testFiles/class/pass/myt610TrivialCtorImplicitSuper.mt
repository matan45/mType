// MYT-610: a constructor without `: super(...)` calls the parent's
// 0-argument constructor first. A child constructor that only copies
// arguments used to take the trivial fast path and skip that call, so the
// parent's constructor body never ran (q.a read 0).
class P {
    public static int made = 0;
    public int a;
    public constructor() {
        this.a = 9;
        P::made = P::made + 1;
    }
}

class Q extends P {
    public int k;
    public constructor(int k) {}
}

class Mid extends P {
    public constructor() {}
}

class Leaf extends Mid {
    public int k;
    public constructor(int k) {}
}

function build(int i): int {
    Leaf leaf = new Leaf(i);
    return leaf.a + leaf.k;
}

Q q = new Q(4);
print(q.a);
print(q.k);
Leaf leaf = new Leaf(5);
print(leaf.a);
print(leaf.k);
int s = 0;
for (int i = 0; i < 200; i = i + 1) {
    s = s + build(i);
}
print(s);
int t = 0;
for (int i = 0; i < 3000; i = i + 1) {
    t = t + new Q(i).a;
}
print(t);
print(P::made);

// Expected output:
// 9
// 4
// 9
// 5
// 21700
// 27000
// 3202
