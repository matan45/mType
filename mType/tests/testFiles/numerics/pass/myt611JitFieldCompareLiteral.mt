// MYT-611: a field compared with a literal or a local in JIT-compiled code:
// the field load is a boxed slot, the other operand a raw one. Every operator
// on int, float (including NaN) and bool fields answers as the interpreter.
class Cell {
    public int count;
    public float weight;
    public bool live;
    public constructor(int c, float w, bool l) { this.count = c; this.weight = w; this.live = l; }
}

// NaN is inf - inf, with inf from repeated squaring.
function makeNan(): float {
    float big = 1000000.0;
    for (int i = 0; i < 10; i++) {
        big = big * big;
    }
    return big - big;
}

function score(Cell c, int n, float f): int {
    int s = 0;
    if (c.count < n) { s = s + 1; }
    if (c.count <= n) { s = s + 2; }
    if (c.count > n) { s = s + 4; }
    if (c.count >= n) { s = s + 8; }
    if (c.count == n) { s = s + 16; }
    if (c.count != n) { s = s + 32; }
    if (n < c.count) { s = s + 64; }
    if (c.weight < f) { s = s + 128; }
    if (c.weight >= f) { s = s + 256; }
    if (c.weight == f) { s = s + 512; }
    if (c.weight != f) { s = s + 1024; }
    if (c.live == true) { s = s + 2048; }
    if (c.live != true) { s = s + 4096; }
    return s;
}

Cell cell = new Cell(7, 2.5, true);
Cell odd = new Cell(9, makeNan(), false);
int total = 0;
for (int i = 0; i < 300; i = i + 1) {
    total = total + score(cell, 7, 2.5);
}
print(total);
print(score(cell, 7, 2.5));
print(score(cell, 9, 3.5));
print(score(cell, 5, 1.5));
print(score(odd, 9, 2.5));

// Expected output:
// 852600
// 2842
// 3235
// 3436
// 5146
