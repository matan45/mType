// MYT-601: a failing `(T) o` in a free generic function, after the function
// is JIT-compiled. The interpreter throws "Cannot cast Tag to Num"; before the
// fix the compiled function passed the Tag through and the script finished.
// The mismatch happens only on the last iteration, so both the function and
// the loop are compiled when it fires.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

function <T> asT(Object o): T {
    return (T) o;
}

Object o = new Num(1);
int sum = 0;
for (int r = 0; r < 3000; r = r + 1) {
    if (r == 2999) { o = new Tag(); }
    Num got = asT<Num>(o);
    sum = sum + got.v;
}
print(sum);
