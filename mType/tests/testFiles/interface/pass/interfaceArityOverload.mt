// MYT-581: an interface overloads a method name by parameter count. The class
// implements every overload, in any declaration order, and calls resolve by
// name plus argument count through both the interface and the class receiver.

interface Counter {
    function bump(): int;
    function bump(int by): int;
    function bump(int by, int times): int;
}

class SimpleCounter implements Counter {
    private int n;
    public constructor() { this.n = 0; }
    public function bump(int by, int times): int { this.n = this.n + by * times; return this.n; }
    public function bump(): int { this.n = this.n + 1; return this.n; }
    public function bump(int by): int { this.n = this.n + by; return this.n; }
}

Counter c = new SimpleCounter();
print(c.bump());
print(c.bump(5));
print(c.bump(2, 3));
SimpleCounter s = new SimpleCounter();
print(s.bump(10));
print(s.bump());

// Expected output:
// 1
// 6
// 12
// 10
// 11
