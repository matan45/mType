// The store into a private field of an array element.
class Box {
    private int p;
    protected int q;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.q = v; this.f = v; this.n = v; }
}

function change(Box[] boxes): void { boxes[0].p = 5; }
change([new Box(1)]);
