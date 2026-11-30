// MYT-600: storing a `Num[][]` into a row of `Num[][]` (a `Num[]` slot) is a
// dimension mismatch. Array-valued element stores were not checked at all.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Num[][] grid = new Num[1][1];
Num[][][] cube = new Num[1][1][1];
grid[0] = cube[0];
print("unreachable");
