// MYT-749: an element of an `Int[]` that was never set is no Int: reading it
// where null is not allowed raises, in a function, a loop and compiled code.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Point {
    public int x = 1;
    public Point[] next = new Point[1];
    public constructor() { }
    public function getX(): int { return this.x; }
}

interface Read { function run(): void; }
function attempt(string name, Read read): void {
    try { read.run(); print(name + ": no exception"); }
    catch (NullPointerException e) { print(name + ": " + e.getMessage()); }
}
function take(Int value): void { print(value); }
function give(Int[] items): Int { return items[1]; }

Int[] a = new Int[2];
a[0] = 5;
attempt("set", () -> { print(a[0] + 1); });
attempt("operand", () -> { print(a[1] + 1); });
attempt("compare", () -> { print(a[1] < 3); });
attempt("variable", () -> { Int _x = a[1]; });
attempt("unboxed", () -> { int _x = a[1]; });
attempt("argument", () -> { take(a[1]); });
attempt("return", () -> { give(a); });
attempt("compound", () -> { a[1] += 1; });
attempt("element", () -> { a[0] = a[1]; });
attempt("for", () -> { for (Int x : a) { print(x); } });
Point[] points = new Point[2];
attempt("call", () -> { points[1].getX(); });
attempt("row", () -> { Int[][] rows = new Int[2][]; print(rows[1].length); });
attempt("chain", () -> { new Point().next[0].getX(); });

function sum(Int[] values, int rounds): int {
    int total = 0;
    for (int round = 0; round < rounds; round++) {
        for (int i = 0; i < values.length; i++) { total += values[i]; }
    }
    return total;
}
function walk(Point[] all): int {
    int total = 0;
    for (Point p : all) { total += p.x; }
    return total;
}
Int[] full = [1, 2, 3];
Point[] set = [new Point(), new Point()];
int kept = 0;
for (int i = 0; i < 3000; i++) { kept += sum(full, 1) + walk(set); }
print(kept);
full = new Int[3];
full[0] = 1;
attempt("compiled index", () -> { sum(full, 1); });
attempt("compiled for", () -> { walk(points); });
