// MYT-610: a constructor parameter named like a field binds to it before the
// body runs, also when the constructor only copies arguments and takes the
// trivial fast path (NEW copies the arguments and skips the call). That path
// used to drop the binding: `new B(5).k` read 0. A parameter with another
// name binds nothing, and a body write to the same field still wins.
class B {
    public int k;
    public constructor(int k) {}
}

class D {
    public int x;
    public int z;
    public constructor(int k, int z) { this.x = z; }
}

class E {
    public int k;
    public constructor(int z) {}
}

class W {
    public int a;
    public int b;
    public constructor(int a, int b) { this.a = b; }
}

value class V {
    public int k;
    public constructor(int k) {}
}

function make(int i): int {
    B b = new B(i);
    return b.k;
}

print(new B(5).k);
D d = new D(7, 8);
print(d.x);
print(d.z);
print(new E(3).k);
W w = new W(1, 2);
print(w.a);
print(w.b);
print(new V(2).k);
int s = 0;
for (int i = 0; i < 200; i = i + 1) {
    s = s + make(i);
}
print(s);
int t = 0;
for (int i = 0; i < 3000; i = i + 1) {
    t = t + new B(i).k;
}
print(t);

// Expected output:
// 5
// 8
// 8
// 0
// 2
// 2
// 2
// 19900
// 4498500
