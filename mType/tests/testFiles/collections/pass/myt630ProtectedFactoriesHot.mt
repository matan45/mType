// MYT-630 item 4: AbstractSet.newEmptySet and AbstractList.newEmptyList (and
// their overrides in HashSet, LinkedHashSet, TreeSet, ArrayList, LinkedList)
// are protected. The bases' set algebra and subList call them on `this`, here
// in a loop long enough for inline caches and the JIT, on a store-backed
// HashSet too.
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/LinkedHashSet.mt";
import * from "../../lib/collections/TreeSet.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/primitives/Int.mt";

function fill(Set<Int> s, int low, int high): void {
    for (int i = low; i < high; i = i + 1) {
        s.add(i);
    }
}

// union 9, intersection 3, difference 3 for {0..5} and {3..8}
function algebra(Set<Int> a, Set<Int> b): int {
    return a.union(b).size() * 100 + a.intersection(b).size() * 10 + a.difference(b).size();
}

Set<Int> hashA = new HashSet<Int>();
Set<Int> hashB = new HashSet<Int>();
Set<Int> linkedA = new LinkedHashSet<Int>();
Set<Int> linkedB = new LinkedHashSet<Int>();
Set<Int> treeA = new TreeSet<Int>((x, y) -> x.getValue() - y.getValue());
Set<Int> treeB = new TreeSet<Int>((x, y) -> x.getValue() - y.getValue());
fill(hashA, 0, 6);
fill(hashB, 3, 9);
fill(linkedA, 0, 6);
fill(linkedB, 3, 9);
fill(treeA, 0, 6);
fill(treeB, 3, 9);

int setTotal = 0;
for (int i = 0; i < 3000; i = i + 1) {
    if (i % 3 == 0) {
        setTotal = setTotal + algebra(hashA, hashB);
    } else if (i % 3 == 1) {
        setTotal = setTotal + algebra(linkedA, linkedB);
    } else {
        setTotal = setTotal + algebra(treeA, treeB);
    }
}
print(setTotal);

List<Int> array = new ArrayList<Int>();
List<Int> linked = new LinkedList<Int>();
for (int i = 0; i < 10; i = i + 1) {
    array.add(i);
    linked.add(i);
}
int listTotal = 0;
for (int i = 0; i < 3000; i = i + 1) {
    List<Int> source = array;
    if (i % 2 == 1) {
        source = linked;
    }
    List<Int> sub = source.subList(2, 5);
    listTotal = listTotal + sub.size() * 10 + sub.get(0).getValue();
}
print(listTotal);

// Expected output:
// 2799000
// 96000
