// MYT-606: a float slot set from an int holds a float, so it prints like a
// float: 1000000 in a float local, field or static field prints 1e+06, while
// the int prints 1000000 (floats use the default float formatting). It used
// to print 1000000, the int that was stored. `copyHot` runs 3000 rounds, so
// the field-to-field store `dst.r = src.n` runs JIT-compiled.
class H {
    public float r;
    public int n;
    public static float s;
    public constructor() { this.r = 0; this.n = 0; }
}

function copyHot(int rounds): float {
    H src = new H();
    H dst = new H();
    for (int k = 0; k < rounds; k = k + 1) {
        src.n = 1000000 + k;
        dst.r = src.n;
    }
    return dst.r;
}

int i = 1000000;
float f = i;
print(i);
print(f);
H h = new H();
h.r = 1000000;
print(h.r);
H::s = i;
print(H::s);
print(copyHot(3000));

// Expected output:
// 1000000
// 1e+06
// 1e+06
// 1e+06
// 1.003e+06
