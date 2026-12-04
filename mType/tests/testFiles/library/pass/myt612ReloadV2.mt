// MYT-612 (hot reload): version 2 of myt612ReloadV1.mt. P gains a field
// before the others, so every field index moves (a: 0 -> 1, b: 1 -> 2); code
// warmed on version 1 must not read version 2's objects with version 1's
// layout.
class P {
    public int z;
    public int a;
    public int b;
    public constructor(int a, int b) { this.z = 100; this.a = a; this.b = b; }
    public function sum(): int { return this.a * 10 + this.b + this.z; }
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
