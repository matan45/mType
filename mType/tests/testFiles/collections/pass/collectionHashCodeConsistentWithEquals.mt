// MYT-573: for every pair of equal collections, hashCode() is equal too - lists
// across implementations, sets and maps across insertion orders, on
// store-backed and script-backed instances. Prints one line per kind.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Cell {
    int r;
    int c;
    constructor(int r, int c) { this.r = r; this.c = c; }
    public function hashCode(): int { return this.r * 7 + this.c; }
    public function equals(Cell other): bool { return this.r == other.r && this.c == other.c; }
}

function check(string label, bool equal, bool hashesEqual): void {
    print(label + ": equal " + equal + ", consistent " + (!equal || hashesEqual));
}

ArrayList<String> la = new ArrayList<String>();
LinkedList<String> lb = new LinkedList<String>();
la.add(new String("p")); la.add(new String("q"));
lb.add(new String("p")); lb.add(new String("q"));
check("lists", la.equals(lb), la.hashCode() == lb.hashCode());

HashSet<Int> sa = new HashSet<Int>();
HashSet<Int> sb = new HashSet<Int>();
for (int i = 0; i < 20; i++) { sa.add(new Int(i)); sb.add(new Int(19 - i)); }
check("int sets", sa.equals(sb), sa.hashCode() == sb.hashCode());

HashSet<Cell> ca = new HashSet<Cell>();
HashSet<Cell> cb = new HashSet<Cell>();
for (int i = 0; i < 10; i++) { ca.add(new Cell(i, i + 1)); cb.add(new Cell(9 - i, 10 - i)); }
check("user sets", ca.equals(cb), ca.hashCode() == cb.hashCode());

HashMap<Int, Int> ma = new HashMap<Int, Int>();
HashMap<Int, Int> mb = new HashMap<Int, Int>();
for (int i = 0; i < 20; i++) { ma.put(new Int(i), new Int(i * 3)); mb.put(new Int(19 - i), new Int((19 - i) * 3)); }
check("int maps", ma.equals(mb), ma.hashCode() == mb.hashCode());

HashMap<Cell, String> ua = new HashMap<Cell, String>();
HashMap<Cell, String> ub = new HashMap<Cell, String>();
for (int i = 0; i < 10; i++) { ua.put(new Cell(i, 0), new String("v")); ub.put(new Cell(9 - i, 0), new String("v")); }
check("user maps", ua.equals(ub), ua.hashCode() == ub.hashCode());

// Expected output:
// lists: equal true, consistent true
// int sets: equal true, consistent true
// user sets: equal true, consistent true
// int maps: equal true, consistent true
// user maps: equal true, consistent true
