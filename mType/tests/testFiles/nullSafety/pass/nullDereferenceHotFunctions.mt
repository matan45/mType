// The same dereferences in functions of their own, which the JIT compiles
// before the null arrives: the check is the compiled code's.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/exceptions/NullPointerException.mt";
import * from "../../lib/primitives/Int.mt";

class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}

class Holder {
    public int[] numbers;
    public ArrayList<Int> list;
    public HashSet<Int> names;
    public constructor(bool filled) {
        if (filled) {
            this.numbers = [1, 2];
            this.list = new ArrayList<Int>();
            this.list.add(new Int(3));
            this.names = new HashSet<Int>();
            this.names.add(new Int(4));
        }
    }
}

function readField(Point[] a): int { return a[0].x; }
function writeField(Point[] a): void { a[0].x = 5; }
function lengthOf(Holder h): int { return h.numbers.length; }
function readElement(Holder h): int { return h.numbers[1]; }
function writeElement(Holder h): void { h.numbers[1] = 2; }
function eachNumber(Holder h): int { int s = 0; for (int v : h.numbers) { s += v; } return s; }
function eachListed(Holder h): int { int s = 0; for (Int v : h.list) { s += v.getValue(); } return s; }
function eachNamed(Holder h): int { int s = 0; for (Int v : h.names) { s += v.getValue(); } return s; }

function all(Point[] a, Holder h, int which): int {
    if (which == 0) { return readField(a); }
    if (which == 1) { writeField(a); return a[0].x; }
    if (which == 2) { return lengthOf(h); }
    if (which == 3) { return readElement(h); }
    if (which == 4) { writeElement(h); return 0; }
    if (which == 5) { return eachNumber(h); }
    if (which == 6) { return eachListed(h); }
    return eachNamed(h);
}

Point[] full = [new Point(5)];
Point[] empty = new Point[1];
Holder filled = new Holder(true);
Holder bare = new Holder(false);
for (int which = 0; which < 8; which++) {
    int sum = 0;
    for (int i = 0; i < 3000; i++) { sum += all(full, filled, which); }
    string caught = "nothing thrown";
    for (int i = 0; i < 3; i++) {
        try { all(empty, bare, which); } catch (NullPointerException e) { caught = e.getMessage(); }
    }
    print(sum + " " + caught);
}
