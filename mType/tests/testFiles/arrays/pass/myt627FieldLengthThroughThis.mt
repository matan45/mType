// MYT-627: a class may declare a field named `length`. Reading it through
// `this` (a method, the constructor, a void method that also writes it) reads
// the field; it compiled as an array length and failed with
// "ARRAY_LENGTH_LOCAL: Invalid array type".
class Rope {
    public int length;
    public constructor(int n) {
        this.length = n;
        print("ctor sees " + this.length);
    }
    public function size(): int { return this.length; }
    public function grow(int by): void { this.length = this.length + by; }
    public function isLongerThan(Rope other): bool { return this.length > other.length; }
}

Rope r = new Rope(7);
print(r.size());
r.grow(3);
print(r.size());
print(r.isLongerThan(new Rope(4)));

// Expected output:
// ctor sees 7
// 7
// 10
// ctor sees 4
// true
