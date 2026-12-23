class Box { private int p; public int n; public constructor() { this.p = 1; this.n = 1; } }
function sum(Box b, int times): int {
    int s = 0;
    for (int i = 0; i < times; i++) {
        if (i < 4000) { s += b.n; }
        else {
            s += b.p; // here
        }
    }
    return s;
}
print(sum(new Box(), 5000));
