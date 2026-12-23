// An element of a two-dimensional array.
class Box {
    private int p;
    protected int q;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.q = v; this.f = v; this.n = v; }
}

Box[][] grid = new Box[1][1];
grid[0][0] = new Box(1);
grid[0][0].p = 5;
