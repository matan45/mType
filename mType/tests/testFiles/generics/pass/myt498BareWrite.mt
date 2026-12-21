// MYT-498: a bare write to a field inherited from a generic parent stores
// the field. It used to declare a new local of the same name and leave the
// field unchanged.
class Tag { }

class CounterBase<T> {
    public int baseCount;
    public constructor() { this.baseCount = 3; }
}

class Counter extends CounterBase<Tag> {
    public constructor(): super() {}
    public function bump(): void {
        baseCount = 99;
        print(baseCount);
    }
    public function read(): int { return this.baseCount; }
}

Counter c = new Counter();
c.bump();
print(c.read());

// Expected output:
// 99
// 99
