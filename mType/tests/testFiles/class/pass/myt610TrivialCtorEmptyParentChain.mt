// MYT-610: a parent constructor that does nothing (an empty body, or the
// default constructor of a class without one) leaves the child's
// arguments-only constructor on the trivial fast path. The child's auto-bound
// and copied fields are set, and the inherited fields keep their defaults.
class Empty {
    public constructor() {}
}

class NoCtor {
    public int n;
}

class Mid extends Empty {
    public constructor() {}
}

class A1 extends Empty {
    public int k;
    public constructor(int k) {}
}

class A2 extends NoCtor {
    public int k;
    public constructor(int k) {}
}

class Leaf extends Mid {
    public int k;
    public int j;
    public constructor(int k, int v) { this.j = v; }
}

function mk(int i): int {
    Leaf leaf = new Leaf(i, i + 1);
    return leaf.k + leaf.j;
}

print(new A1(6).k);
A2 a2 = new A2(11);
print(a2.k);
print(a2.n);
print(new NoCtor().n);
Leaf leaf = new Leaf(3, 4);
print(leaf.k);
print(leaf.j);
int s = 0;
for (int i = 0; i < 200; i = i + 1) {
    s = s + mk(i);
}
print(s);
int t = 0;
for (int i = 0; i < 3000; i = i + 1) {
    t = t + new A2(i).k;
}
print(t);

// Expected output:
// 6
// 11
// 0
// 0
// 3
// 4
// 40000
// 4498500
