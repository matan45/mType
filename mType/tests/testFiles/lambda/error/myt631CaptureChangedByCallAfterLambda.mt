// MYT-631: a call of a method that changes `this` stores a new value object
// into the variable, so to a lambda that captured the variable by value
// (MYT-612: one per iteration) it is an assignment after the capture.
value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): void { this.n = this.n + 1; }
    public function get(): int { return this.n; }
}

interface Reader { function read(): int; }

Reader[] readers = new Reader[2];
for (int i = 0; i < 2; i++) {
    Counter c = new Counter(i);
    readers[i] = () -> c.get();
    c.bump();
}
print(readers[0].read());
