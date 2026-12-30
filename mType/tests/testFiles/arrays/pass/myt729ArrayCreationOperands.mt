// MYT-729: compiled by BytecodeOptimizationTestSuite, which checks the operand
// counts of the array creations (no storage mark on any; `new T[n]` has the mark
// of a type parameter).
class Cell {
    public int n;
    public constructor(int n) { this.n = n; }
}
class Maker<T> {
    public constructor() { }
    public function one(int n): T[] { return new T[n]; }
    public function cells(int n): Cell[] { return new Cell[n]; }
    public function grid(int n): T[][] { return new T[n][n]; }
}
function literal(): Cell[] { return [new Cell(1), new Cell(2)]; }

Maker<Cell> maker = new Maker<Cell>();
print(maker.one(4).length);
print(maker.grid(3).length);
print(literal()[1].n);
