// MYT-581 hot variant: both overloads called 1000 times through one
// interface-typed call site that sees two receiver classes, so the inline
// caches and the JIT must pick the overload by arity.

interface Acc {
    function add(int x): void;
    function add(int x, int y): void;
    function total(): int;
}

class SumAcc implements Acc {
    private int t;
    public constructor() { this.t = 0; }
    public function add(int x, int y): void { this.t = this.t + x + y; }
    public function add(int x): void { this.t = this.t + x; }
    public function total(): int { return this.t; }
}

class MaxAcc implements Acc {
    private int t;
    public constructor() { this.t = 0; }
    public function add(int x): void { if (x > this.t) { this.t = x; } }
    public function add(int x, int y): void { if (x * y > this.t) { this.t = x * y; } }
    public function total(): int { return this.t; }
}

function feed(Acc acc, int n): int {
    int i = 0;
    while (i < n) {
        acc.add(i);
        acc.add(i, 2);
        i = i + 1;
    }
    return acc.total();
}

print(feed(new SumAcc(), 1000));
print(feed(new MaxAcc(), 1000));
print(feed(new SumAcc(), 1000));

// Expected output:
// 1001000
// 1998
// 1001000
