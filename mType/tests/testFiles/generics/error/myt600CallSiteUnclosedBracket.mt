// MYT-600: a `[` without its `]` in call-site type arguments is a parse error.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Ids {
    public static function <T> id(T x): T { return x; }
}

Num[] a = new Num[1];
Ids::id<Num[>(a);
