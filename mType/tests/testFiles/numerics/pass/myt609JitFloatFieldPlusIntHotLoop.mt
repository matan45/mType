// MYT-609: the ticket's hot loop `t = t + h.r * 2` with a float field. The 2
// is widened at compile time (MYT-606) and the JIT unboxes the field's float
// with the interpreter's check. Before MYT-606 the JIT read the float as an
// int and printed 1500 (the interpreter 12000).
class H {
    public float r;
    public constructor(float r) {}
}

function scaled(H h, int n): float {
    float t = 0.0;
    for (int i = 0; i < n; i = i + 1) {
        t = t + h.r * 2;
    }
    return t;
}

H h = new H(1.5);
float t = 0.0;
for (int i = 0; i < 4000; i = i + 1) {
    t = t + h.r * 2;
}
print(t);
float u = 0.0;
for (int i = 0; i < 300; i = i + 1) {
    u = u + scaled(h, 10);
}
print(u);

// Expected output:
// 12000
// 9000
