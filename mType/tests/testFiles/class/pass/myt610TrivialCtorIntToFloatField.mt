// MYT-610: an int argument stored into a float field is widened by the
// constructor's bytecode (MYT-606), whether it is auto-bound or copied in the
// body. The trivial fast path copied the raw int instead, so the float field
// held an int (`f / 2` printed 0 or failed in the JIT).
class F {
    public float f;
    public constructor(int f) {}
}

class F2 {
    public float f;
    public constructor(int v) { this.f = v; }
}

function half(int i): float {
    return new F(i).f / 2;
}

print(new F(7).f / 2);
print(new F2(5).f / 2);
float s = 0.0;
for (int i = 0; i < 200; i = i + 1) {
    s = s + half(i);
}
print(s);
float t = 0.0;
for (int i = 0; i < 3000; i = i + 1) {
    t = t + new F2(i % 10).f / 4;
}
print(t);

// Expected output:
// 3.5
// 2.5
// 9950
// 3375
