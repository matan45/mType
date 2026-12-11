// MYT-600: T inferred from both a `T` and a `T[]` argument must agree.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function <T> pick(T fallback, T[] items): T {
    return items[0];
}

Num[] a = new Num[1];
a[0] = new Num(5);
Num p = pick(new Num(1), a);
print(p.v);

// Expected output:
// 5
