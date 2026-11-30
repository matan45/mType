// MYT-599: a `Bx<Num[]>` local that never escapes its loop body. Escape
// analysis may allocate it with NEW_STACK, and the hot loop is long enough to
// reach the JIT/OSR tiers, so the full class name `Bx<Num[]>` goes through
// every allocation path.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
}

function sumLengths(Num[] a, int n): int {
    int total = 0;
    for (int i = 0; i < n; i = i + 1) {
        Bx<Num[]> b = new Bx<Num[]>(a);
        Num[] items = b.get();
        total = total + items.length;
    }
    return total;
}

Num[] a = new Num[3];
print(sumLengths(a, 50000));

// Expected output:
// 150000
