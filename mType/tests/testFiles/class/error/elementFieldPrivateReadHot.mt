// The first access happens in compiled code: the check is the JIT's.
class Box {
    private int p;
    protected int q;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.q = v; this.f = v; this.n = v; }
}

function sum(Box[] boxes, int times): int {
    int s = 0;
    for (int i = 0; i < times; i++) {
        if (i < 4000) { s += boxes[0].n; } else { s += boxes[0].p; }
    }
    return s;
}
print(sum([new Box(1)], 5000));
