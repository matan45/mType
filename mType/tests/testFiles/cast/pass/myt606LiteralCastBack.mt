// MYT-606: a literal array held as Object casts back to its array type, and
// answers `isClassOf T` / `(T)` for a type argument naming that array type.
// Literals used to be Object[] at run time, so `(int[]) o` threw
// "cannot cast Object[] to int[]".
class Num { public int v; public constructor(int v) { this.v = v; } }

function <T> isT(Object o): bool {
    return o isClassOf T;
}

function <T> asT(Object o): T {
    return (T) o;
}

Object o = [1, 2];
int[] back = (int[]) o;
print(back[1]);
Object nums = [new Num(3)];
Num[] numsBack = (Num[]) nums;
print(numsBack[0].v);
print(isT<Num[]>(nums));
print(isT<int[]>(nums));
Num[] viaT = asT<Num[]>(nums);
print(viaT[0].v);

// Expected output:
// 2
// 3
// true
// false
// 3
