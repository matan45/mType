// MYT-606: `isClassOf` on arrays in compiled code (3000 rounds, so `count`
// is JIT-compiled). The JIT's instanceof helper answered false for every
// array, so a hot loop diverged from the interpreter, even for `new` arrays.
class Num { public int v; public constructor(int v) { this.v = v; } }

function count(Object o, int rounds): int {
    int c = 0;
    for (int k = 0; k < rounds; k = k + 1) {
        if (o isClassOf Num[]) { c = c + 1; }
        if (o isClassOf Object) { c = c + 1; }
        if (o isClassOf int[]) { c = c + 1; }
    }
    return c;
}

Num[] lit = [new Num(1)];
print(count(lit, 3000));
print(count(new Num[2], 3000));
print(count([1, 2], 3000));

// Expected output:
// 6000
// 6000
// 6000
