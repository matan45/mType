// The compiler does not know the element's class here: the store into the
// final field is refused at run time.
class Box {
    private int p;
    protected int q;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.q = v; this.f = v; this.n = v; }
}

function <T extends Box> put(T[] boxes): void { boxes[0].f = 9; }
put<Box>([new Box(1)]);
print("stored");
