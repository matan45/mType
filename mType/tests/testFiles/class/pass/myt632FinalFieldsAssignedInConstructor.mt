// MYT-632: a final field is assigned by a constructor of its class through
// `this`. These stores stay legal now that a store anywhere else is a compile
// error, and the run-time check (the inline caches of both tiers) still lets
// each object take its one store, also once the constructor is hot.

class Counter {
    public int n;
    constructor(int n) { this.n = n; }
}

class Box {
    public final int count;
    public final Counter fixed;
    public final string label = "box";

    constructor(int count) {
        this.count = count;
        this.fixed = new Counter(count * 10);
    }
}

class Signed {
    public final int sign;

    constructor(int value) {
        if (value < 0) {
            this.sign = -1;
        } else {
            this.sign = 1;
        }
    }
}

class Base {
    public final int id;
    constructor(int id) { this.id = id; }
}

class Child extends Base {
    public final int extra;
    constructor(int id, int extra) : super(id) { this.extra = extra; }
}

// The store sits in a loop that runs once per object: the same store site
// takes many objects (the inline cache's hit path).
class Looped {
    public final int value;
    constructor(int n) {
        for (int i = 0; i < n; i++) {
            this.value = i + 100;
        }
    }
}

Box b = new Box(3);
print("box " + b.count + " " + b.fixed.n + " " + b.label);

// The object a final field holds can still change.
b.fixed.n = 31;
print("held object changed " + b.fixed.n);

print("signed " + new Signed(-5).sign + " " + new Signed(5).sign);

Child c = new Child(7, 8);
print("child " + c.id + " " + c.extra);

int total = 0;
for (int k = 0; k < 20000; k++) {
    Looped once = new Looped(1);
    Box hot = new Box(k);
    total = total + once.value + hot.count;
}
print("hot total " + total);

// Expected output:
// box 3 30 box
// held object changed 31
// signed -1 1
// child 7 8
// hot total 201990000
