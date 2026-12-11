// MYT-600: inference peels one array dimension at a time: `T[]` against
// `Num[][]` binds T = Num[], and `T[][]` against `Num[][]` binds T = Num.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function <T> firstOf(T[] items): T {
    return items[0];
}

function <T> rowOf(T[][] grid): T[] {
    return grid[0];
}

Num[][] g = new Num[1][1];
g[0][0] = new Num(7);
Num[] whole = firstOf(g);
print(whole[0].v);
Num[] row = rowOf(g);
print(row[0].v);

// Expected output:
// 7
// 7
