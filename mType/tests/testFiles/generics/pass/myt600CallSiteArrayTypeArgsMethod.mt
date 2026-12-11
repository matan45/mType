// MYT-600: array types as explicit type arguments of an instance method, a
// safe call (`?.`) and a static method.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Ids {
    public constructor() {}
    public function <T> id(T x): T { return x; }
    public static function <T> sid(T x): T { return x; }
}

Ids m = new Ids();
Ids? mm = m;
Num[] a = new Num[1];
a[0] = new Num(2);
Num[][] g = new Num[1][1];
g[0][0] = new Num(6);

Num[][] r1 = m.id<Num[][]>(g);
print(r1[0][0].v);
Num[]? r2 = mm?.id<Num[]>(a);
print(r2 != null);
Num[][] r3 = Ids::sid<Num[][]>(g);
print(r3[0][0].v);

// Expected output:
// 6
// true
// 6
