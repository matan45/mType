// MYT-611: `a[i].field` read and written on an array of value objects in
// JIT-compiled code. The compiled element-field helpers cast every element
// to a reference object, so a value-object element crashed the process once
// `bump` and `peek` were compiled (300 calls).
value class P {
    public int x;
    public constructor(int x) { this.x = x; }
}

function bump(P[] a, int i, int v): int {
    a[i].x = v;
    return a[i].x;
}

function peek(P[] a, int i): int {
    return a[i].x;
}

P[] ps = new P[3];
for (int i = 0; i < 3; i = i + 1) {
    ps[i] = new P(i);
}
int t = 0;
for (int i = 0; i < 300; i = i + 1) {
    t = t + bump(ps, i % 3, i) + peek(ps, (i + 1) % 3);
}
print(t);
print(ps[0].x + ps[1].x + ps[2].x);

// Expected output:
// 89106
// 894
