// MYT-728: generated accessors of a generic class in a hot function.
import * from "../../lib/primitives/Int.mt";

@Data
class Cell<T> { private T? item; private int n; }

function walk(Cell<Int> cell, int turns): int {
    int total = 0;
    for (int i = 0; i < turns; i++) {
        cell.setItem(i % 3);
        cell.setN(cell.getN() + 1);
        Int? item = cell.getItem();
        if (item != null) { total = total + item.getValue(); }
    }
    return total + cell.getN();
}
print(walk(new Cell<Int>(), 30000));
