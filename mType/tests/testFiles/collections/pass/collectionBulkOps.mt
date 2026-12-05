// MYT-574: addRange / containsAll / removeAll / retainAll take any Iterable (or
// Collection) and return whether the collection changed. removeAll removes every
// occurrence. Runs on lists, a set (Int and user-class elements) and through
// interface-typed receivers.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/primitives/Int.mt";

class Tag {
    public int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id; }
    public function equals(Tag other): bool { return this.id == other.id; }
    public function toString(): string { return "t" + this.id; }
}

function ints(int[] values): ArrayList<Int> {
    ArrayList<Int> out = new ArrayList<Int>();
    for (int i = 0; i < values.length; i++) {
        out.add(new Int(values[i]));
    }
    return out;
}

ArrayList<Int> a = ints([1, 2, 2, 3]);
LinkedList<Int> b = new LinkedList<Int>();
print("addRange from ArrayList: " + b.addRange(a) + " -> " + b.toString());
print("addRange of nothing: " + b.addRange(new ArrayList<Int>()));
print("containsAll [2, 3]: " + b.containsAll(ints([2, 3])) + ", [2, 9]: " + b.containsAll(ints([2, 9])));
print("removeAll [2] (both copies): " + b.removeAll(ints([2])) + " -> " + b.toString());
print("removeAll [9]: " + b.removeAll(ints([9])));
List<Int> lb = b;
print("retainAll [3, 4] via List: " + lb.retainAll(ints([3, 4])) + " -> " + lb.toString());
print("retainAll [3]: " + lb.retainAll(ints([3])));

Set<Int> si = new HashSet<Int>();
print("set addRange with duplicates: " + si.addRange(ints([5, 5, 6])) + ", size " + si.size());
print("set addRange already present: " + si.addRange(ints([5, 6])));
print("set removeAll: " + si.removeAll(ints([6, 7])) + ", size " + si.size());

HashSet<Tag> st = new HashSet<Tag>();
ArrayList<Tag> tags = new ArrayList<Tag>();
for (int i = 1; i <= 4; i++) {
    tags.add(new Tag(i));
}
st.addRange(tags);
ArrayList<Tag> keep = new ArrayList<Tag>();
keep.add(new Tag(2));
keep.add(new Tag(4));
Collection<Tag> ct = st;
print("user-class retainAll: " + ct.retainAll(keep) + ", size " + ct.size() + ", contains t4: " + ct.contains(new Tag(4)));
print("user-class containsAll: " + ct.containsAll(keep));

// Expected output:
// addRange from ArrayList: true -> [1, 2, 2, 3]
// addRange of nothing: false
// containsAll [2, 3]: true, [2, 9]: false
// removeAll [2] (both copies): true -> [1, 3]
// removeAll [9]: false
// retainAll [3, 4] via List: true -> [3]
// retainAll [3]: false
// set addRange with duplicates: true, size 2
// set addRange already present: false
// set removeAll: true, size 1
// user-class retainAll: true, size 2, contains t4: true
// user-class containsAll: true
