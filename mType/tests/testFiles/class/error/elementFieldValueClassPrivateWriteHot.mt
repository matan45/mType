// The first store happens in compiled code.
value class Pair {
    private int p;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.f = v; this.n = v; }
    public function peek(): int { return this.p; }
}

function fill(Pair[] pairs, int times): int {
    for (int i = 0; i < times; i++) {
        if (i < 4000) { pairs[0].n = i; } else { pairs[0].p = i; }
    }
    return pairs[0].peek();
}
print(fill([new Pair(1)], 5000));
