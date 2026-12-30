// MYT-498: for-each over a subclass whose generic parent implements
// Iterable.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";

class Tag {
    public string n;
    public constructor(string n) { this.n = n; }
}

class Bag<T> implements Iterable<Tag> {
    protected ArrayList<Tag> items;
    public constructor() { this.items = new ArrayList<Tag>(); }
    public function add(Tag s): void { this.items.add(s); }
    public function iterator(): Iterator<Tag> { return this.items.iterator(); }
    public function toArray(): Tag[] { return this.items.toArray(); }
}

class TagBag extends Bag<Tag> {
    public constructor(): super() {}
}

TagBag b = new TagBag();
b.add(new Tag("x"));
b.add(new Tag("y"));
for (Tag s : b) { print(s.n); }

// Expected output:
// x
// y
