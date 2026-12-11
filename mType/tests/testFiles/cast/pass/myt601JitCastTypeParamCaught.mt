// MYT-601: a failing `(T) o` in a JIT-compiled generic function must throw
// like the interpreter does, and the caller must be able to catch it. Before
// the fix jit_cast_typeparam copied the value through unchanged, so every
// cast "succeeded" once the function was compiled.

import * from "../../lib/exceptions/Exception.mt";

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

Object num = new Num(1);
Object tag = new Tag();
int ok = 0;
int failed = 0;
for (int r = 0; r < 3000; r = r + 1) {
    Object o = num;
    if (r % 3 == 0) { o = tag; }
    try {
        Num got = asT<Num>(o);
        ok = ok + got.v;
    } catch (Exception e) {
        failed = failed + 1;
    }
}
print(ok);
print(failed);

// Expected output:
// 2000
// 1000
