// MYT-498: a parameter or local named like an inherited field of a generic
// parent still wins over the field, and the field stays reachable as
// this.name.
class Tag { }

class Base<T> {
    protected int value;
    public constructor() { this.value = 7; }
}

class Kid extends Base<Tag> {
    public constructor(): super() {}
    public function param(int value): int { return value; }
    public function local(): int {
        int value = 3;
        value = value + 1;
        return value;
    }
    public function field(): int { return value + this.value; }
}

Kid k = new Kid();
print(k.param(1) + " " + k.local() + " " + k.field());

// Expected output:
// 1 4 14
