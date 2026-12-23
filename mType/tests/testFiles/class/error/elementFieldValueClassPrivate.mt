// A value object in an array has private fields too.
value class Pair {
    private int p;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.f = v; this.n = v; }
    public function peek(): int { return this.p; }
}

Pair[] pairs = [new Pair(1)];
print(pairs[0].p);
