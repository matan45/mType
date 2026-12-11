// MYT-601: `(T) o` inside a free generic function, past the JIT threshold.
// A matching cast must keep returning the value once the function is
// compiled (jit_cast_typeparam now runs the interpreter's cast).

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function <T> asT(Object o): T {
    return (T) o;
}

Object o = new Num(2);
int sum = 0;
for (int r = 0; r < 3000; r = r + 1) {
    Num got = asT<Num>(o);
    sum = sum + got.v;
}
print(sum);

// Expected output:
// 6000
