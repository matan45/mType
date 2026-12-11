// MYT-600: T is inferred from a `T[]` parameter. Inference compared "T[]" with
// "Num[]" as plain names and failed with "Cannot infer type parameter(s) 'T'".

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function <T> countAll(T[] items): int {
    return items.length;
}

function <T> firstOf(T[] items): T {
    return items[0];
}

Num[] a = new Num[2];
a[0] = new Num(5);
a[1] = new Num(6);
print(countAll(a));
Num n = firstOf(a);
print(n.v);

// Expected output:
// 2
// 5
