// Top-level code is outside the class: the read was refused there, the store was not.
class Box {
    private int p;
    protected int q;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.q = v; this.f = v; this.n = v; }
}

Box box = new Box(1);
box.p = 2;
print("stored");
