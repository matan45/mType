// Generated equality with something that is no object of a class: a value class
// instance, an array, a lambda, a primitive. Reading its fields crashed.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}
value class Cell {
    public int x;
    public constructor(int x) { this.x = x; }
}
interface Step { function run(int n): int; }

function count(Object a, Object b, int n): int {
    int equal = 0;
    for (int i = 0; i < n; i++) {
        if (a.equals(b)) { equal++; }
        if (b.equals(a)) { equal++; }
    }
    return equal;
}

Object point = new Point(3);
Step step = n -> n;
for (int round = 0; round < 2; round++) {
    int n = 2 + round * 2000;
    print(count(point, new Point(3), n) + " " + count(point, new Cell(3), n) + " " + count(point, new int[1], n));
    print(count(point, new Int(3), n) + " " + count(point, new String("3"), n) + " " + count(new Cell(3), new Cell(3), n));
}
print(point.equals(step));
