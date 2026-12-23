// The store into a protected field of an array element.
class Box {
    private int p;
    protected int q;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.q = v; this.f = v; this.n = v; }
}

Box[] boxes = [new Box(1)];
boxes[0].q = 5;
