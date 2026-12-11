// MYT-611: a value object read from an array is a copy in JIT-compiled code,
// as in the interpreter: writing the array's element afterwards does not
// change the value already read.
value class P {
    public int x;
    public constructor(int x) { this.x = x; }
}

function readThenWrite(P[] a, int v): int {
    P before = a[0];
    a[0].x = v;
    return before.x * 1000 + a[0].x;
}

P[] ps = new P[1];
ps[0] = new P(1);
int last = 0;
for (int i = 0; i < 300; i = i + 1) {
    last = readThenWrite(ps, i % 7 + 2);
}
print(last);
print(ps[0].x);

// Expected output:
// 6007
// 7
