// A private field of a value object in a variable, first read in compiled
// code: the JIT did not check it.
value class Pair {
    private int p;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.f = v; this.n = v; }
    public function peek(): int { return this.p; }
}

function sum(Pair pair, int times): int {
    int s = 0;
    for (int i = 0; i < times; i++) {
        if (i < 4000) { s += pair.n; } else { s += pair.p; }
    }
    return s;
}
print(sum(new Pair(1), 5000));
