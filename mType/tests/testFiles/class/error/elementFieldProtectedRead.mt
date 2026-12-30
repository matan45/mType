// A protected field of an array element is the class's and its subclasses'.
class Box {
    private int p;
    protected int q;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.q = v; this.f = v; this.n = v; }
}

Box[] boxes = [new Box(1)];
print(boxes[0].q);
