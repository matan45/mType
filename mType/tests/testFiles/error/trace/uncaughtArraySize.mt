// MYT-743: as uncaughtDivision, for an array of a negative size.
class Buffer {
    private int[] cells;
    public constructor(int size) { this.cells = new int[size]; }
    public function size(): int { return this.cells.length; }
}
function make(int size): int { return new Buffer(size).size(); }

int total = 0;
for (int i = 0; i < 200; i++) { total = total + make(i % 7); }
print(total);
print(make(0 - total));
