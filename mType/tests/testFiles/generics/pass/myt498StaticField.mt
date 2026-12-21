// MYT-498: a static field of a generic parent, read and written by its bare
// name from an instance method and a static method of the subclass. There is
// one field, the parent's.
class Tag { }

class Base<T> {
    public static int total = 0;
}

class Kid extends Base<Tag> {
    public constructor() { }
    public function add(int n): void {
        total = total + n;
        total++;
    }
    public static function read(): int { return total; }
}

Kid k = new Kid();
k.add(10);
k.add(5);
print(Kid::read());
print(Base::total);

// Expected output:
// 17
// 17
