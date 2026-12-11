// MYT-612 (hot reload): version 1 of a script that LibraryTestSuite_FormatV16
// loads, warms (field inline caches, JIT, constructor fast path), then
// replaces with myt612ReloadV2.mt, whose class P has another field layout.
class P {
    public int a;
    public int b;
    public constructor(int a, int b) { this.a = a; this.b = b; }
    public function sum(): int { return this.a * 10 + this.b; }
}

function readB(P p): int { return p.b; }

function run(): int {
    int total = 0;
    for (int i = 0; i < 3000; i = i + 1) {
        P p = new P(1, 2);
        p.b = p.b + i % 2;
        total = total + readB(p) + p.sum();
    }
    return total;
}
