// MYT-601: `isClassOf T` inside a free generic function gave wrong results
// once the function was JIT-compiled. The interpreter pushes a call frame that
// adopts the bindings staged by BIND_TYPE_ARGS; the interpreter->JIT call path
// and the JIT inliner pushed none, so T resolved against the caller's frame.
// 3000 iterations cross the function JIT threshold (100) and the loop OSR
// threshold (500), so every call path is exercised.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

function <T> isTf(Object o): bool {
    return o isClassOf T;
}

// Forwards its own binding to isTf.
function <U> fwd(Object o): bool {
    return isTf<U>(o);
}

// Calls isTf with a different, concrete binding than its own.
function <U> mix(Object o): bool {
    return isTf<Num>(o);
}

Num n = new Num(1);
int hits = 0;
int wrong = 0;
int forwarded = 0;
int mixed = 0;
for (int r = 0; r < 3000; r = r + 1) {
    if (isTf<Num>(n)) { hits = hits + 1; }
    if (isTf<Tag>(n)) { wrong = wrong + 1; }
    if (fwd<Num>(n)) { forwarded = forwarded + 1; }
    if (mix<Tag>(n)) { mixed = mixed + 1; }
}
print(hits);
print(wrong);
print(forwarded);
print(mixed);

// Expected output:
// 3000
// 0
// 3000
// 3000
