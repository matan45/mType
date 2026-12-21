// MYT-654: toString / hashCode / equals on an array held in an Object
// parameter, in functions called often enough to be JIT-compiled (100
// calls). The JIT's method-call helpers had no array branch and threw
// "JIT: cannot call method 'Object::hashCode'"; the interpreter answers
// through ObjectExecutor::invokeArrayObjectMethod. Both tiers now share
// ArrayObjectMethods. hashCode is an identity hash, so only its stability
// is printed.
import * from "../../lib/Object.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
    public function toString(): string { return "Num" + this.v; }
}

function describe(Object x): string { return x.toString(); }
function hash(Object x): int { return x.hashCode(); }
function same(Object x, Object y): bool { return x.equals(y); }

function run(int[] a, int[] b, string[] s, Num[] ns, Object grid, Object n, int rounds): string {
    int h0 = hash(a);
    string last = "";
    int stable = 0;
    int eq = 0;
    for (int i = 0; i < rounds; i = i + 1) {
        last = describe(a) + " " + describe(s) + " " + describe(ns) + " " + describe(grid) + " " + describe(n);
        if (hash(a) == h0 && hash(b) != h0) { stable = stable + 1; }
        if (same(a, a) && !same(a, b) && !same(a, n) && same(grid, grid)) { eq = eq + 1; }
    }
    return last + " | " + stable + " " + eq;
}

print(run(new int[3], new int[3], new string[2], new Num[2], new int[2][3], new Num(7), 3000));

// Expected output:
// int[3] string[2] Num[2] array[2] Num7 | 3000 3000
