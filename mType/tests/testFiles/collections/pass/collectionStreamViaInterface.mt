// MYT-574: stream() is declared on Collection, so a Collection-typed (or
// List/Set-typed) receiver can stream without a cast. Every collection gets it
// once, from AbstractCollection.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/primitives/Int.mt";

function evensCount(Collection<Int> c): int {
    return c.stream().filter(x -> x.getValue() % 2 == 0).count();
}

Collection<Int> a = new ArrayList<Int>();
Collection<Int> b = new LinkedList<Int>();
Collection<Int> c = new HashSet<Int>();
Collection<Int> d = new ArrayQueue<Int>();
Collection<Int> e = new Stack<Int>();
for (int i = 1; i <= 6; i++) {
    a.add(new Int(i)); b.add(new Int(i)); c.add(new Int(i)); d.add(new Int(i)); e.add(new Int(i));
}
print("evens: " + evensCount(a) + " " + evensCount(b) + " " + evensCount(c) + " " + evensCount(d) + " " + evensCount(e));

List<Int> list = new ArrayList<Int>();
list.add(new Int(3));
list.add(new Int(4));
Stream<Int> doubled = list.stream().map<Int>(x -> new Int(x.getValue() * 2));
print("List stream: " + doubled.count());

Set<Int> set = new HashSet<Int>();
set.add(new Int(9));
print("Set stream anyMatch: " + set.stream().anyMatch(x -> x.getValue() == 9));

// Expected output:
// evens: 3 3 3 3 3
// List stream: 2
// Set stream anyMatch: true
