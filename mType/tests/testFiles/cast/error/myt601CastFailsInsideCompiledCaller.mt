// MYT-601: a failing `(T) o` inside a generic function called from another
// JIT-compiled function. The compiled caller used to run on with the failed
// call's placeholder result ("Invalid binary operation" on `g.v`); it now
// leaves the function and the cast error surfaces as in the interpreter.
// 300 iterations compile both functions (threshold 100) but not the loop.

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

function getV(Object o): int {
    Num g = asT<Num>(o);
    return g.v;
}

Object o = new Num(2);
int sum = 0;
int r = 0;
while (r < 300) {
    if (r == 299) { o = new Tag(); }
    sum = sum + getV(o);
    r = r + 1;
}
print(sum);
