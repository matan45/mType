// MYT-631: a method that changes `this` replaces the value object in the
// variable it is called on, so it cannot be called on a final variable.
// (The call ran on a copy and the change was dropped without a word.)
value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): void { this.n = this.n + 1; }
    public function get(): int { return this.n; }
}

function go(): int {
    final Counter c = new Counter(1);
    print(c.get());
    c.bump();
    return c.get();
}

print(go());
