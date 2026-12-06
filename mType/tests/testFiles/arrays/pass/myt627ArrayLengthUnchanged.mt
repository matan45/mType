// MYT-627: `.length` on anything array-typed is still the array length: rows
// of a 2-D array, an array field, a generic `T[]` parameter, a field whose type
// argument is an array, and an array held in an Object (unknown static type).
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}
class Box<T> {
    public T v;
    public constructor(T v) { this.v = v; }
}
class Grid {
    public int[][] cells;
    public constructor() { this.cells = new int[3][4]; }
    public function rows(): int { return this.cells.length; }
    public function cols(): int { return this.cells[0].length; }
}
function <T> count(T[] items): int { return items.length; }

int[][] m = new int[2][5];
print(m.length + " " + m[1].length);

Grid g = new Grid();
print(g.rows() + " " + g.cols());

Num[] nums = new Num[6];
print(count<Num>(nums));

Box<Num[]> b = new Box<Num[]>(new Num[7]);
print(b.v.length);

Object o = new int[4];
print(o.length);

// Expected output:
// 2 5
// 3 4
// 6
// 7
// 4
