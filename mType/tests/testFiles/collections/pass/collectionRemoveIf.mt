// MYT-574: removeIf(Predicate<T>) removes every element the filter accepts and
// returns whether any was removed. On ArrayList it is an in-place two-pass
// compaction: adjacent matches are all removed (no element skipped after a
// removed one). HashSet runs it for Int (native store) and user-class elements.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

class Tag {
    public int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id; }
    public function equals(Tag other): bool { return this.id == other.id; }
}

ArrayList<Int> al = new ArrayList<Int>();
int[] values = [2, 4, 4, 5, 6, 7, 8, 8];
for (int i = 0; i < values.length; i++) {
    al.add(new Int(values[i]));
}
print("ArrayList removed evens: " + al.removeIf(x -> x.getValue() % 2 == 0) + " -> " + al.toString());
print("ArrayList nothing to remove: " + al.removeIf(x -> x.getValue() > 100) + " -> " + al.toString());

List<Int> ll = new LinkedList<Int>();
for (int i = 0; i < values.length; i++) {
    ll.add(new Int(values[i]));
}
print("LinkedList via List: " + ll.removeIf(x -> x.getValue() == 4 || x.getValue() == 8) + " -> " + ll.toString());

Collection<Int> q = new ArrayQueue<Int>();
Collection<Int> s = new Stack<Int>();
for (int i = 1; i <= 5; i++) {
    q.add(new Int(i));
    s.add(new Int(i));
}
print("ArrayQueue: " + q.removeIf(x -> x.getValue() > 3) + " -> " + q.toString());
print("Stack: " + s.removeIf(x -> x.getValue() < 3) + " -> " + s.toString());

HashSet<Int> hi = new HashSet<Int>();
HashSet<Tag> ht = new HashSet<Tag>();
for (int i = 1; i <= 6; i++) {
    hi.add(new Int(i));
    ht.add(new Tag(i));
}
print("HashSet<Int>: " + hi.removeIf(x -> x.getValue() % 3 == 0) + ", size " + hi.size() + ", contains 3: " + hi.contains(new Int(3)));
print("HashSet<Tag>: " + ht.removeIf(t -> t.id % 3 == 0) + ", size " + ht.size() + ", contains 6: " + ht.contains(new Tag(6)));

// Expected output:
// ArrayList removed evens: true -> [5, 7]
// ArrayList nothing to remove: false -> [5, 7]
// LinkedList via List: true -> [2, 5, 6, 7]
// ArrayQueue: true -> [1, 2, 3]
// Stack: true -> [5, 4, 3]
// HashSet<Int>: true, size 4, contains 3: false
// HashSet<Tag>: true, size 4, contains 6: false
