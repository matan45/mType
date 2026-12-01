// MYT-605: `Cls::X < y` is a comparison. After a scope-resolved name, `<`
// starts type arguments only when it reads as a type-argument list followed
// by `(`, as on the free-function and `.m<` paths; `Cls::m<Num>(x)` calls
// still parse.
class Num { public int v; public constructor(int v) { this.v = v; } }

class Lim {
    public static int MAX = 5;
    public static function <T> keep(T x): T { return x; }
}

int n = 3;
print(Lim::MAX < n);
print(n < Lim::MAX);
print(Lim::MAX <= 5);
print(Lim::MAX > n);
bool either = Lim::MAX < n || Lim::MAX > n;
print(either);
Num kept = Lim::keep<Num>(new Num(7));
print(kept.v);

// Expected output:
// false
// true
// true
// true
// true
// 7
