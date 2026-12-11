// MYT-587 AC5/AC6: a seeded pseudo-random sequence of 2000 puts and removes
// runs against a TreeMap and a HashMap. Afterwards they hold the same
// mappings (equals both ways, same size, every key found with its value), the
// TreeMap's keys are strictly ascending, and its height respects the AVL
// bound. This is the main defence for the rebalancing on removal.
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";

class Lcg {
    int state;
    constructor(int seed) { this.state = seed; }
    public function next(int bound): int {
        this.state = (this.state * 1103515245 + 12345) % 2147483648;
        return (this.state / 65536) % bound;
    }
}

Lcg random = new Lcg(2024);
TreeMap<Int, Int> tree = TreeMap::natural<Int, Int>();
HashMap<Int, Int> hash = new HashMap<Int, Int>();
int removedBoth = 0;
for (int i = 0; i < 2000; i = i + 1) {
    int key = random.next(500);
    if (random.next(3) == 0) {
        bool a = tree.remove(key);
        bool b = hash.remove(key);
        if (a != b) { print("remove disagrees at step " + i); }
        if (a) { removedBoth = removedBoth + 1; }
    } else {
        tree.put(key, i);
        hash.put(key, i);
    }
}
Int[] keys = tree.getKeys();
bool ascending = true;
for (int j = 1; j < keys.length; j = j + 1) {
    if (keys[j - 1].getValue() >= keys[j].getValue()) { ascending = false; }
}
bool sameValues = true;
for (Int k : keys) {
    if (tree.get(k).getValue() != hash.get(k).getValue()) { sameValues = false; }
}
int bound = 1;
int p = 2;
while (p < tree.size() + 2) { p = p * 2; bound = bound + 1; }
print("sizes equal: " + (tree.size() == hash.size()) + ", equals both ways: " + tree.equals(hash) + " " + hash.equals(tree));
print("keys ascending: " + ascending + ", values agree: " + sameValues + ", removes " + (removedBoth > 0) + ", height " + tree.height() + " <= 1.45*log2 bound: " + (tree.height() * 100 <= 145 * bound));

// Expected output:
// sizes equal: true, equals both ways: true true
// keys ascending: true, values agree: true, removes true, height 10 <= 1.45*log2 bound: true
