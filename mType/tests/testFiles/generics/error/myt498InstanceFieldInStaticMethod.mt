// MYT-498: an instance field of a generic parent is not visible by its bare
// name in a static method of the subclass.
class Tag { }

class Base<T> {
    protected int count;
    public constructor() { this.count = 1; }
}

class Kid extends Base<Tag> {
    public constructor(): super() {}
    public static function peek(): int { return count; }
}

print(Kid::peek());
