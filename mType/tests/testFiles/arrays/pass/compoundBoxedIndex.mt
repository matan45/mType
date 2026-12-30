// The index of a compound assignment may be an Int: it is evaluated once, and
// unboxed once.

import { Int } from "../../lib/primitives/Int.mt";

int calls = 0;
function boxed(): Int { calls++; return new Int(1); }
function row(): Int { calls += 10; return new Int(0); }

function report(string what, string result): void {
    print(what + ": " + result + " calls=" + calls);
    calls = 0;
}

class Cell { public int v = 5; public string s = "s"; }
value class Point { public int x; public constructor(int x) { this.x = x; } }

int[] a = [10, 20];
a[boxed()] += 1;
report("a[boxed()] += 1", a[0] + " " + a[1]);
a[boxed()] -= 2; a[boxed()] *= 3; a[boxed()] /= 2; a[boxed()] %= 10;
report("every operator", a[0] + " " + a[1]);
int now = (a[boxed()] += 4);
report("as a value", now + " " + a[1]);
int old = a[boxed()]++;
int next = --a[boxed()];
report("++ and --", old + " " + next + " " + a[1]);

int[][] m = [[1, 2], [3, 4]];
m[row()][boxed()] += 5;
m[boxed()][row()] *= 2;
report("m[row()][boxed()] += 5", m[0][1] + " " + m[1][0]);

string[] names = ["x", "y"];
names[boxed()] += "!";
report("string", names[0] + names[1]);

Cell[] cells = [new Cell(), new Cell()];
cells[boxed()].v += 2;
cells[boxed()].s += "?";
cells[boxed()].v++;
report("a field of an element", cells[1].v + cells[1].s + " " + cells[0].v);

Point[] points = [new Point(1), new Point(2)];
points[boxed()].x += 3;
int x = points[boxed()].x++;
report("a field of a value object", points[0].x + " " + points[1].x + " " + x);

// The target is read before the right side, which may change the index.
Int at = new Int(0);
a = [1, 2];
a[at] += (at = new Int(1)) + 10;
report("the right side sets the index", a[0] + " " + a[1] + " at=" + at);
int[] order = [0, 1];
order[order[boxed()]] += boxed() + 1;
report("nested", order[0] + " " + order[1]);

interface Step { function run(int by): int; }
Step step = by -> { return a[boxed()] += by; };
step.run(5);
report("in a lambda", step.run(5) + " " + a[1]);

function hot(int[] counts, Int[] indexes): int {
    int sum = 0;
    for (int i = 0; i < 20000; i++) {
        counts[indexes[i % 2]] += 1;
        counts[boxed()] += 2;
        sum += (counts[indexes[i % 2]] -= 1);
    }
    return sum;
}
int[] counts = [0, 0];
report("hot loop", hot(counts, [new Int(0), new Int(1)]) + " " + counts[0] + " " + counts[1]);
