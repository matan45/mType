// MYT-610: `A::b::m<Num>(...)` names method `m` on `A::b`. The generic form
// used to keep only the first two parts, so it silently called the static
// generic method `A::b<Num>` and dropped `m`. It now reports the missing
// class `A::b`, like the non-generic form.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class A {
    public static function <T> b(T x): T { return x; }
}

print(A::b::m<Num>(new Num(5)).v);
