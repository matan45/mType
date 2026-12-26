// MYT-749: a field of an element that was never set names the element, for a
// read, a store and a compound store, in a function, a loop and compiled code.
import * from "../../lib/exceptions/NullPointerException.mt";
class Point {
    public int x = 1;
    public Point? next = null;
    public constructor() { }
}
interface Read { function run(): void; }
function attempt(string name, Read read): void {
    try { read.run(); print(name + ": no exception"); }
    catch (NullPointerException e) { print(name + ": " + e.getMessage()); }
}
Point[] some = new Point[2];
some[0] = new Point();
Point?[] open = [null, new Point()];
attempt("set", () -> { print(some[0].x); });
attempt("read", () -> { print(some[1].x); });
attempt("store", () -> { some[1].x = 5; });
attempt("compound", () -> { some[1].x += 5; });
attempt("step", () -> { some[1].x++; });
attempt("null element", () -> { print(open[0]?.x == null); });

function sum(Point[] all, int rounds): int {
    int total = 0;
    for (int round = 0; round < rounds; round++) {
        for (int i = 0; i < all.length; i++) { total += all[i].x; }
    }
    return total;
}
function fill(Point[] all, int rounds): void {
    for (int round = 0; round < rounds; round++) {
        for (int i = 0; i < all.length; i++) { all[i].x = round; }
    }
}
Point[] full = [new Point(), new Point()];
int kept = 0;
for (int i = 0; i < 3000; i++) { kept += sum(full, 1); fill(full, 2); }
print(kept);
attempt("compiled read", () -> { sum(some, 1); });
attempt("compiled store", () -> { fill(some, 1); });
