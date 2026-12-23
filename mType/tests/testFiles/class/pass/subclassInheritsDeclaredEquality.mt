// A subclass that adds no instance field and declares neither equals nor
// hashCode inherits the pair its parent declares: there is no state the
// parent's methods could miss, so the MYT-274 "must override BOTH" rule does
// not apply. A generic parent and a grandparent behave the same way.

class Tag {
    private int id;

    public constructor(int id) {
        this.id = id;
    }

    public function equals(Object other): bool {
        if (!(other isClassOf Tag)) {
            return false;
        }
        Tag that = (Tag) other;
        return this.id % 10 == that.id % 10;
    }

    public function hashCode(): int {
        return this.id % 10;
    }
}

class SubTag extends Tag {
    public static int made = 0;

    public constructor(int id) : super(id) {
        SubTag::made = SubTag::made + 1;
    }
}

class LeafTag extends SubTag {
    public constructor(int id) : super(id) {
    }
}

class Cell<T> {
    protected int weight;

    public constructor(int weight) {
        this.weight = weight;
    }

    public function equals(Object other): bool {
        return true;
    }

    public function hashCode(): int {
        return 7;
    }
}

class TagCell extends Cell<Tag> {
    public constructor(int weight) : super(weight) {
    }
}

print(new SubTag(3).equals(new SubTag(13)));
print(new SubTag(3).equals(new SubTag(4)));
print(new SubTag(13).hashCode());
print(new Tag(3).equals(new LeafTag(23)));
print(new LeafTag(23).equals(new Tag(3)));
print(new LeafTag(24).hashCode());
print(new TagCell(1).equals(new TagCell(2)));
print(new TagCell(1).hashCode());

// Expected output:
// true
// false
// 3
// true
// true
// 4
// true
// 7
