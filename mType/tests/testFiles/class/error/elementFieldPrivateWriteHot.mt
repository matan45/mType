// The first store happens in compiled code: the check is the JIT's.
class Box {
    private int p;
    protected int q;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.q = v; this.f = v; this.n = v; }
}

function fill(Box[] boxes, int times): void {
    for (int i = 0; i < times; i++) {
        if (i < 4000) { boxes[0].n = i; } else { boxes[0].p = i; }
    }
}
fill([new Box(1)], 5000);
print("stored");
