// MYT-574: the bulk operations read a snapshot of their argument first, so the
// receiver may be the argument: xs.removeAll(xs) empties xs, xs.addRange(xs)
// doubles it and terminates, xs.retainAll(xs) and xs.containsAll(xs) change
// nothing.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
LinkedList<Int> ys = new LinkedList<Int>();
HashSet<Int> zs = new HashSet<Int>();
for (int i = 1; i <= 3; i++) {
    xs.add(new Int(i));
    ys.add(new Int(i));
    zs.add(new Int(i));
}
print("ArrayList addRange(self): " + xs.addRange(xs) + " -> " + xs.toString());
print("LinkedList addRange(self): " + ys.addRange(ys) + " -> " + ys.toString());
print("HashSet addRange(self): " + zs.addRange(zs) + ", size " + zs.size());
print("containsAll(self): " + xs.containsAll(xs));
print("retainAll(self): " + xs.retainAll(xs) + ", size " + xs.size());
print("ArrayList removeAll(self): " + xs.removeAll(xs) + ", empty " + xs.isEmpty());
print("LinkedList removeAll(self): " + ys.removeAll(ys) + ", empty " + ys.isEmpty());
print("HashSet removeAll(self): " + zs.removeAll(zs) + ", empty " + zs.isEmpty());

// Expected output:
// ArrayList addRange(self): true -> [1, 2, 3, 1, 2, 3]
// LinkedList addRange(self): true -> [1, 2, 3, 1, 2, 3]
// HashSet addRange(self): false, size 3
// containsAll(self): true
// retainAll(self): false, size 6
// ArrayList removeAll(self): true, empty true
// LinkedList removeAll(self): true, empty true
// HashSet removeAll(self): true, empty true
