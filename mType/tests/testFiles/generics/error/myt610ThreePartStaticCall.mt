// MYT-610: the non-generic twin of myt610ThreePartGenericStaticCall: a static
// call name is split at its LAST `::`, so `A::b::m(...)` is `m` on `A::b`
// and both forms report the same error.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class A {
    public static function <T> b(T x): T { return x; }
}

print(A::b::m(new Num(5)).v);
