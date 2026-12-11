// MYT-631: a method that changes `this`, called before the lambda captures
// the per-iteration variable, is seen by the lambda; a method that only reads
// may be called after the capture.
value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): void { this.n = this.n + 1; }
    public function get(): int { return this.n; }
}

interface Reader { function read(): int; }

Reader[] readers = new Reader[3];
int seen = 0;
for (int i = 0; i < 3; i++) {
    Counter c = new Counter(i * 10);
    c.bump();
    readers[i] = () -> c.get();
    seen = seen + c.get();
}
print(readers[0].read() + " " + readers[1].read() + " " + readers[2].read() + " seen " + seen);

// Expected output:
// 1 11 21 seen 33
