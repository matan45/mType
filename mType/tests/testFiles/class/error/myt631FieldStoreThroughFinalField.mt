// MYT-631: `b.fixed.n = 5` replaces the value object in the final field
// `fixed`. With the inline cache on the store went through; the interpreter
// alone raised "Cannot assign to final field" at run time.
value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
}

class Box {
    public final Counter fixed;
    public constructor() { this.fixed = new Counter(1); }
}

Box b = new Box();
b.fixed.n = 5;
print(b.fixed.n);
