// MYT-738: what a statement leaves on the operand stack keeps the loops after it
// from being compiled. These left something: a for-each that closes an iterator,
// `super(...)` and `this(...)`, a constructor that sets the fields its
// parameters are named after, and a constructor or a method run by
// `super.name()` that has locals.
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

class Steps implements Iterator<Int> {
    private int at = 0;
    public constructor() {}
    public function hasNext(): bool { return this.at < 3; }
    public function next(): Int { this.at = this.at + 1; return new Int(this.at); }
    public function close(): void { this.at = 0; }
}

class Three implements Iterable<Int> {
    public constructor() {}
    public function iterator(): Iterator<Int> { return new Steps(); }
    public function toArray(): Int[] { return new Int[0]; }
}

function afterForEach(Three three): int {
    int sum = 0;
    for (Int x : three) { sum = sum + x.getValue(); }
    for (int i = 0; i < 2000; i++) { sum = sum + i % 5; }
    return sum;
}

class Base {
    public int size;
    public int total = 0;
    public constructor(int size) {
        int sum = 0;
        for (int i = 0; i < 2000; i++) { sum = sum + i % size; }
        this.total = sum;
    }
    public function weigh(int step): int {
        int sum = 0;
        int twice = step * 2;
        for (int i = 0; i < 2000; i++) { sum = sum + i % twice; }
        return sum;
    }
}

class Derived extends Base {
    public string name;
    public int extra = 1;
    public constructor(string name, int size) : super(size) {
        int sum = 0;
        for (int i = 0; i < 2000; i++) { sum = sum + i % 3; }
        this.extra = this.extra + sum;
    }
    public constructor(string name) {
        this(name, 4);
        int sum = 0;
        for (int i = 0; i < 2000; i++) { sum = sum + i % 7; }
        this.extra = this.extra + sum;
    }
    @Override
    public function weigh(int step): int { return super.weigh(step) + 1; }
}

print(afterForEach(new Three()));
Derived one = new Derived("one", 5);
print(one.name + " " + one.size + " " + one.total + " " + one.extra + " " + one.weigh(2));
Derived two = new Derived("two");
print(two.name + " " + two.size + " " + two.total + " " + two.extra + " " + two.weigh(3));

int sum = 0;
for (Int x : new Three()) { sum = sum + x.getValue(); }
for (int i = 0; i < 2000; i++) { sum = sum + i % 5; }
print(sum);
