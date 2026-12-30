// The first subclass key comes after thousands of plain ones, in a loop that is
// compiled by then: every entry stays, before and after it.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";

class Cell {
    public int row;
    public int col;
    public constructor(int row, int col) { this.row = row; this.col = col; }
}
class Marked extends Cell {
    public constructor(int row, int col) : super(row, col) {}
}

function cell(int i, int foreignAt): Cell {
    if (i == foreignAt || (i > foreignAt && i % 1000 == 0)) { return new Marked(i, i % 7); }
    return new Cell(i, i % 7);
}

function fill(int count, int foreignAt): string {
    HashMap<Cell, Int> map = new HashMap<Cell, Int>();
    HashSet<Cell> set = new HashSet<Cell>();
    int added = 0;
    for (int i = 0; i < count; i++) {
        map.put(cell(i, foreignAt), new Int(i));
        if (set.add(cell(i, foreignAt))) { added = added + 1; }
    }
    int found = 0;
    int sum = 0;
    for (int i = 0; i < count; i++) {
        if (set.contains(cell(i, foreignAt))) { found = found + 1; }
        Int? value = map.get(cell(i, foreignAt));
        if (value != null) { sum = sum + value.getValue(); }
    }
    int marked = 0;
    for (Cell c : map) { if (c isClassOf Marked) { marked = marked + 1; } }
    return map.size() + " " + added + " " + found + " " + sum + " " + marked;
}

print("none: " + fill(9000, 100000));
print("late: " + fill(9000, 7500));
print("early: " + fill(9000, 0));

// One call site that sees both kinds of map.
int total = 0;
for (int round = 0; round < 3000; round++) {
    HashMap<Cell, Int> m = new HashMap<Cell, Int>();
    m.put(new Cell(1, round), 1);
    if (round % 7 == 3) { m.put(new Marked(1, round), 2); }
    m.put(new Cell(2, round), 3);
    total = total + m.size();
}
print("mixed: " + total);
