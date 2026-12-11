// MYT-611: comparisons of an object's field with a literal or a local, the
// shape `obj.field < n` takes in most loops. In JIT-compiled code the field
// load is a boxed slot and the other operand a raw one, so every compare
// here crosses that boundary: int ordering, int equality, float ordering and
// bool equality. Covers the boxed-vs-primitive compare path (no other
// benchmark does).

class Cell {
    public int count;
    public float weight;
    public bool live;
    public constructor(int c, float w, bool l) {
        this.count = c;
        this.weight = w;
        this.live = l;
    }
}

Cell cell = new Cell(7, 2.5, true);

int N = 2000000;
int hits = 0;
for (int i = 0; i < N; i = i + 1) {
    if (cell.count < 10) { hits = hits + 1; }
    if (cell.count == 7) { hits = hits + 1; }
    if (cell.weight > 1.5) { hits = hits + 1; }
    if (cell.live == true) { hits = hits + 1; }
    if (i >= cell.count) { hits = hits + 1; }
}

print("field_compare_hot hits=" + hits);
