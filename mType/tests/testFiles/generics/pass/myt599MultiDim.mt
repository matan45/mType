// MYT-599: a two-dimensional array type argument (`Bx<Num[][]>`) keeps both
// dimensions.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

Num[][] grid = new Num[2][3];
grid[1][2] = new Num(9);
Bx<Num[][]> b = new Bx<Num[][]>(grid);
Num[][] g = b.get();
print(g.length);
print(g[1].length);
print(g[1][2].v);

// Expected output:
// 2
// 3
// 9
