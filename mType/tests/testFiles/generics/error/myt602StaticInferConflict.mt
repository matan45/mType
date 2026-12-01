// MYT-602 (3): `S::keep(new Num(1))` infers T = Num from its argument, which
// conflicts with the declared Bx<Tag>. It used to compile.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

class S {
    public static function <T> keep(T x): Bx<T> { return new Bx<T>(x); }
}

Bx<Tag> b = S::keep(new Num(1));
