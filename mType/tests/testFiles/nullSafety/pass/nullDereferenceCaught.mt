// Every dereference of a null is a NullPointerException the script can catch,
// in the interpreter and in compiled code: a field and an element nothing has
// assigned yet hold null whatever their declared type.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/NullPointerException.mt";
import * from "../../lib/primitives/Int.mt";

class Point {
    public int x;
    public Point next;
    public constructor() { }
    public function getX(): int { return this.x; }
    public function setX(int x): void { this.x = x; }
}

class Holder {
    public int[] numbers;
    public int[][] grid;
    public Point[] points;
    public Point point;
    public ArrayList<Int> list;
    public HashSet<Int> names;
    public constructor() { }
}

interface Step { function run(Holder h, Point[] a): void; }

Step[] steps = [
    (h, a) -> { int v = a[0].x; },
    (h, a) -> { a[0].x = 1; },
    (h, a) -> { a[0].x += 1; },
    (h, a) -> { int v = a[0].getX(); },
    (h, a) -> { a[0].setX(1); },
    (h, a) -> { int v = h.point.x; },
    (h, a) -> { h.point.x = 1; },
    (h, a) -> { int v = h.point.next.x; },
    (h, a) -> { Point p = h.point; int v = p.x; },
    (h, a) -> { Point p = h.point; p.x = 2; },
    (h, a) -> { int v = h.numbers.length; },
    (h, a) -> { int[] n = h.numbers; int v = n.length; },
    (h, a) -> { int v = h.numbers[0]; },
    (h, a) -> { h.numbers[0] = 1; },
    (h, a) -> { h.numbers[0]++; },
    (h, a) -> { int v = h.grid[0][0]; },
    (h, a) -> { h.grid[0][0] = 1; },
    (h, a) -> { int v = h.points[0].x; },
    (h, a) -> { h.points[0].x = 1; },
    (h, a) -> { for (int v : h.numbers) { print(v); } },
    (h, a) -> { for (Int v : h.list) { print(v); } },
    (h, a) -> { for (Int v : h.names) { print(v); } },
    (h, a) -> { HashSet<Int> s = h.names; for (Int v : s) { print(v); } }
];

// Hot: the last calls run compiled code.
function attempt(Step step, int times): string {
    Holder h = new Holder();
    Point[] a = new Point[1];
    string first = "";
    string last = "";
    for (int i = 0; i < times; i++) {
        try {
            step.run(h, a);
            last = "nothing thrown";
        } catch (NullPointerException e) {
            last = e.getMessage();
        }
        if (i == 0) { first = last; }
    }
    return first == last ? last : first + " / " + last;
}

for (int i = 0; i < steps.length; i++) {
    print(i + ": " + attempt(steps[i], 2000));
}
