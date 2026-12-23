// The same for a store.
value class Pair {
    private int p;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.f = v; this.n = v; }
    public function peek(): int { return this.p; }
}

function fill(Pair pair, int times): int {
    for (int i = 0; i < times; i++) {
        if (i < 4000) { pair.n = i; } else { pair.p = i; }
    }
    return pair.peek();
}
print(fill(new Pair(1), 5000));
