// MYT-600: indexing a `Num[][]` gives a `Num[]` row, an array. It was typed as
// an object, so returning a row from a `Num[]` function failed with "Return
// type mismatch: expected Num[] but got object". Widening to Object still works.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function rowOf(Num[][] grid): Num[] {
    return grid[0];
}

Num[][] grid = new Num[2][1];
grid[0][0] = new Num(3);
Num[] row = grid[0];
print(row[0].v);
print(rowOf(grid)[0].v);
Object o = grid;
print(o != null);

// Expected output:
// 3
// 3
// true
