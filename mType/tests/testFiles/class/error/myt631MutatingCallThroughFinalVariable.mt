// MYT-631: a call on a field of a value object changes the object that holds
// the field, and so the variable that object is in.
value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): void { this.n = this.n + 1; }
}

value class Wrap {
    public Counter inner;
    public constructor() { this.inner = new Counter(1); }
}

function go(): int {
    final Wrap w = new Wrap();
    w.inner.bump();
    return w.inner.n;
}

print(go());
