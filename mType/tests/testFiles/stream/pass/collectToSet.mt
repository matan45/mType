// MYT-578: Collectors::toSet keeps the distinct elements (Int on the native
// store, and a user class with equals/hashCode).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";

class Tag {
    public int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id; }
    public function equals(Tag other): bool { return this.id == other.id; }
}

Int[] nums = [new Int(3), new Int(1), new Int(3), new Int(2), new Int(1)];
Set<Int> distinct = Streams::of<Int>(nums).collect(Collectors::toSet<Int>());
print("Int set size " + distinct.size() + ", has 2: " + distinct.contains(new Int(2)) + ", has 5: " + distinct.contains(new Int(5)));
Tag[] tags = [new Tag(1), new Tag(1), new Tag(2)];
Set<Tag> tagSet = Streams::of<Tag>(tags).collect(Collectors::toSet<Tag>());
print("Tag set size " + tagSet.size());
Set<Int> empty = Streams::empty<Int>().collect(Collectors::toSet<Int>());
print("empty " + empty.isEmpty());

// Expected output:
// Int set size 3, has 2: true, has 5: false
// Tag set size 2
// empty true
