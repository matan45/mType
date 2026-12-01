// MYT-606: the same comparisons in compiled code (5000 rounds, so `count` is
// JIT-compiled). Field loads are boxed in the JIT, where an ordering
// comparison of two boxed values read both as ints: a float read as 0, so
// `h.r > g.r` was false once compiled. `g.r * 2 == 3` compares a boxed float
// with an int literal, which the compiler widens.
class H {
    public float r;
    public int n;
    public constructor(float r, int n) { this.r = r; this.n = n; }
}

function count(H h, H g, int i, float f, int rounds): int {
    int c = 0;
    for (int k = 0; k < rounds; k = k + 1) {
        if (h.r > g.r) { c = c + 1; }
        if (h.r > g.n) { c = c + 1; }
        if (i > f) { c = c + 1; }
        if (i == 2.0) { c = c + 1; }
        if (g.n < h.r) { c = c + 1; }
        if (g.r * 2 == 3) { c = c + 1; }
    }
    return c;
}

H h = new H(2.5, 1);
H g = new H(1.5, 2);
print(count(h, g, 2, 1.5, 5000));

// Expected output:
// 30000
