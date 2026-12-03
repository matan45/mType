// MYT-609: int arithmetic on an int field in JIT-compiled code (a function
// called 300 times and a 4000-iteration loop): the field's boxed int is
// unboxed with the interpreter's check, and the int ops stay ints.
class Counter {
    public int n;
    public constructor(int n) {}
}

function step(Counter c, int i): int {
    return c.n * 3 - i % 7;
}

Counter c = new Counter(5);
int s = 0;
for (int i = 0; i < 4000; i = i + 1) {
    s = s + c.n * 3 - 1;
}
print(s);
int t = 0;
for (int i = 0; i < 300; i = i + 1) {
    t = t + step(c, i);
}
print(t);

// Expected output:
// 56000
// 3603
