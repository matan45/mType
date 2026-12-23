// Another class is outside too.
class Box {
    private int p;
    protected int q;
    public final int f;
    public int n;
    public constructor(int v) { this.p = v; this.q = v; this.f = v; this.n = v; }
}

class Thief { public constructor() { } public function take(Box[] boxes): int { return boxes[0].p; } }
print(new Thief().take([new Box(1)]));
