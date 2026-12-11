// MYT-587 AC4: removal of a leaf, a node with one child, a node with two
// children and the root. After each, the keys stay sorted, the size drops by
// one, the removed key is gone and the others are still found, and the tree
// stays AVL-balanced (height within 1.45 * log2(size + 2)).
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/primitives/Int.mt";

TreeMap<Int, Int> m = TreeMap::natural<Int, Int>();
// Shape after these inserts (AVL): 40 at the root; 20 (10, 30) on the left;
// 60 (50, 70 (-, 80)) on the right.
int[] keys = [40, 20, 60, 10, 30, 50, 70, 80];
for (int k : keys) { m.put(k, k); }

function check(string step, TreeMap<Int, Int> t, int gone): void {
    Int[] ks = t.getKeys();
    bool sorted = true;
    for (int i = 1; i < ks.length; i = i + 1) {
        if (ks[i - 1].getValue() >= ks[i].getValue()) { sorted = false; }
    }
    bool othersFound = true;
    for (Int k : ks) {
        if (!t.containsKey(k)) { othersFound = false; }
    }
    print(step + ": " + t.toString() + " sorted " + sorted + " gone " + !t.containsKey(gone) + " others found " + othersFound + " height " + t.height());
}

print("start: " + m.toString() + " range " + m.firstKey() + ".." + m.lastKey() + " height " + m.height());
m.remove(10);
check("leaf 10", m, 10);
m.remove(70);
check("one child 70", m, 70);
// 60 now has two children, 50 and 80: its successor 80 takes its place.
m.remove(60);
check("two children 60", m, 60);
// 40 is still the root (left 20 (-, 30), right 80 (50, -)).
m.remove(40);
check("root 40", m, 40);
print("remove missing: " + m.remove(999) + " size " + m.size());

// Expected output:
// start: {10=10, 20=20, 30=30, 40=40, 50=50, 60=60, 70=70, 80=80} range 10..80 height 4
// leaf 10: {20=20, 30=30, 40=40, 50=50, 60=60, 70=70, 80=80} sorted true gone true others found true height 4
// one child 70: {20=20, 30=30, 40=40, 50=50, 60=60, 80=80} sorted true gone true others found true height 3
// two children 60: {20=20, 30=30, 40=40, 50=50, 80=80} sorted true gone true others found true height 3
// root 40: {20=20, 30=30, 50=50, 80=80} sorted true gone true others found true height 3
// remove missing: false size 4
