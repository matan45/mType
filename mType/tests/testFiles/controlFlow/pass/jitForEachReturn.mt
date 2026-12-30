// Loops with a return in a for-each: the way out closes the iterator, and the
// function and the loops around the calls are still compiled.
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/primitives/Int.mt";

class Steps implements Iterator<Int> {
    public static int open = 0;
    private int at = 0;
    private int end;
    public constructor(int end) { this.end = end; Steps::open++; }
    public function hasNext(): bool { return this.at < this.end; }
    public function next(): Int { this.at = this.at + 1; return new Int(this.at); }
    public function close(): void { Steps::open--; }
}

class Range implements Iterable<Int> {
    private int end;
    public constructor(int end) { this.end = end; }
    public function iterator(): Iterator<Int> { return new Steps(this.end); }
    public function toArray(): Int[] { return new Int[0]; }
}

function find(Range range, int wanted): int {
    for (Int x : range) { if (x.getValue() == wanted) { return x.getValue() * 2; } }
    return -1;
}

function findPair(Range rows, Range columns, int product): string {
    for (Int a : rows) {
        for (Int b : columns) {
            if (a.getValue() * b.getValue() == product) { return a.getValue() + "x" + b.getValue(); }
        }
    }
    return "none";
}

function findInList(ArrayList<Int> list, int wanted): Int? {
    for (Int x : list) { if (x.getValue() == wanted) { return x; } }
    return null;
}

function findInLinked(LinkedList<Int> list, int wanted): float {
    for (Int x : list) { if (x.getValue() == wanted) { return x.getValue() + 0.5; } }
    return -1.0;
}

// The loop itself gets hot and is left by the return.
function longSearch(int wanted): int {
    int sum = 0;
    for (Int x : new Range(5000)) {
        sum += x.getValue() % 7;
        if (x.getValue() == wanted) { return sum; }
    }
    return -sum;
}

ArrayList<Int> list = new ArrayList<Int>();
LinkedList<Int> linked = new LinkedList<Int>();
for (int i = 1; i <= 5; i++) {
    list.add(new Int(i));
    linked.add(new Int(i));
}

int found = 0;
int pairs = 0;
float sums = 0.0;
Range range = new Range(5);
for (int i = 0; i < 2000; i++) {
    int wanted = i % 7;
    found += find(range, wanted);
    if (findPair(range, range, wanted) != "none") { pairs++; }
    Int? hit = findInList(list, wanted);
    if (hit != null) { found += hit.getValue(); }
    sums += findInLinked(linked, wanted);
}
print(found + " " + pairs + " " + sums);
print(findPair(range, range, 6) + " " + findPair(range, range, 7));
print(longSearch(4000) + " " + longSearch(6000));
print("open: " + Steps::open);
