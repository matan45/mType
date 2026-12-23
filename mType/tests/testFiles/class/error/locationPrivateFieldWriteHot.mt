class Box { private int p; public int n; public constructor() { this.p = 1; this.n = 1; } }
function fill(Box b, int times): void {
    for (int i = 0; i < times; i++) {
        if (i < 4000) { b.n = i; }
        else {
            b.p = i; // here
        }
    }
}
fill(new Box(), 5000);
