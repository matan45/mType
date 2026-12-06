// MYT-585: LinkedHashSet iterates in insertion order; adding a present element
// keeps its place, remove then add moves it last. Set algebra results keep
// the receiver's order. Int and user-class elements, class and Set receivers.
import * from "../../lib/collections/LinkedHashSet.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/primitives/Int.mt";

class Tag {
    int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id % 3; }
    public function equals(Tag other): bool { return this.id == other.id; }
    public function toString(): string { return "t" + this.id; }
}

Set<Int> s = new LinkedHashSet<Int>();
int[] input = [5, 3, 9, 3, 1, 5, 7];
for (int x : input) { s.add(x); }
print("dedup in first-seen order: " + s.toString());
s.remove(3);
s.add(3);
print("remove + add 3 moves it last: " + s.toString() + " size " + s.size());
Set<Int> other = new LinkedHashSet<Int>();
other.add(7); other.add(5); other.add(100);
print("intersection keeps receiver order: " + s.intersection(other).toString());
print("union: " + s.union(other).toString());

LinkedHashSet<Tag> tags = new LinkedHashSet<Tag>();
for (int i = 6; i > 0; i = i - 1) { tags.add(new Tag(i)); }
tags.add(new Tag(4));
string line = "";
for (Tag t : tags) { line = line + t + " "; }
print("user elements: " + line + "contains t2: " + tags.contains(new Tag(2)));

// Expected output:
// dedup in first-seen order: [5, 3, 9, 1, 7]
// remove + add 3 moves it last: [5, 9, 1, 7, 3] size 5
// intersection keeps receiver order: [5, 7]
// union: [5, 9, 1, 7, 3, 100]
// user elements: t6 t5 t4 t3 t2 t1 contains t2: true
