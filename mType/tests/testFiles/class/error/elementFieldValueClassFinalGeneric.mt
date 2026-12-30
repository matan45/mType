// A final field of a value object, its class unknown to the compiler.
value class Pair {
    private int p;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.f = v; this.n = v; }
    public function peek(): int { return this.p; }
}

function <T extends Pair> put(T[] pairs): void { pairs[0].f = 9; }
put<Pair>([new Pair(1)]);
print("stored");
