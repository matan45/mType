// MYT-611: unary minus on a float read from a field. In compiled code the
// field load is a boxed slot, so the operand's type is known only at run
// time; it was unboxed as an int and negated as one.
class Vec {
    public float x;
    public int n;
    public constructor(float x, int n) { this.x = x; this.n = n; }
}

function negX(Vec v): float {
    return -v.x;
}

function negN(Vec v): int {
    return -v.n;
}

Vec v = new Vec(1.5, 4);
float fx = 0.0;
int nn = 0;
for (int i = 0; i < 300; i = i + 1) {
    fx = fx + negX(v);
    nn = nn + negN(v);
}
print(fx);
print(nn);

// Expected output:
// -450
// -1200
