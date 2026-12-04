// MYT-612: a load hands out the value-class element stored in the array
// instead of copying it (MYT-611's copy on every load made a for-each over an
// ArrayList<Int> three times slower in JIT-compiled code). A write to an
// element's field copies first and stores the copy, so every other holder of
// the old element keeps its value, in both tiers.
value class P {
    public int x;
    public constructor(int x) { this.x = x; }
}

function aliasing(int v): int {
    P[] a = new P[2];
    a[0] = new P(1);
    P[] b = new P[2];
    b[0] = a[0];
    P held = a[0];
    b[0].x = v;
    a[0].x = v + 1;
    return held.x * 10000 + a[0].x * 100 + b[0].x;
}

int last = 0;
for (int i = 0; i < 300; i = i + 1) {
    last = aliasing(i % 50 + 2);
}
print(last);

P[][] g = new P[2][2];
g[1][1] = new P(1);
P q = g[1][1];
g[1][1].x = 5;
print(g[1][1].x + " " + q.x);

// Expected output:
// 15251
// 5 1
