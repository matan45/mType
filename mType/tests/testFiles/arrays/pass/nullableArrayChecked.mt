// MYT-749: an array that may be null, used behind a check; `null` returned as one.
import * from "../../lib/primitives/Int.mt";

class Table {
    private Int[]?[] rows = new Int[2][];
    private int[]? sizes = null;
    public constructor() { }
    public function set(int at, Int[] row): void { this.rows[at] = row; }
    public function row(int at): Int[]? { return this.rows[at]; }
    public function none(): int[]? { return null; }
    public function either(bool some): int[]? { return some ? [1, 2, 3] : null; }
    public function sum(): int {
        if (this.sizes == null) { this.sizes = [4, 5]; }
        this.sizes[0]++;
        return this.sizes[0] + this.sizes[1] + this.sizes.length;
    }
}
interface Source { function get(): int[]?; }

Table table = new Table();
print(table.none() == null);
print(table.sum());
table.set(1, [new Int(7), new Int(8)]);
for (int i = 0; i < 2; i++) {
    Int[]? row = table.row(i);
    if (row == null) { print("no row"); continue; }
    int sum = 0;
    for (Int cell : row) { sum += cell; }
    print(sum + " of " + row.length + ", first " + row[0]);
}
int[]? some = table.either(true);
print(some == null ? 0 : some[2]);
print(table.either(false)?.length == null);
Source source = () -> null;
print(source.get() == null);
