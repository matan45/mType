// MYT-606: int -> float widening in compiled code (`halves` runs 4000
// rounds, so it is JIT-compiled). A float local set from an int, and a float
// field set from an int field, hold floats: halving an odd value keeps the
// .5, so it beats the integer half. Each odd round counts twice.
class Acc {
    public float v;
    public int n;
    public constructor() { this.v = 0; this.n = 0; }
}

function halves(int rounds): int {
    int odd = 0;
    Acc acc = new Acc();
    for (int k = 0; k < rounds; k = k + 1) {
        float f = k;
        if (f / 2 > k / 2) { odd = odd + 1; }
        acc.n = k;
        acc.v = acc.n;
        if (acc.v / 2 > k / 2) { odd = odd + 1; }
    }
    return odd;
}

print(halves(4000));

// Expected output:
// 4000
