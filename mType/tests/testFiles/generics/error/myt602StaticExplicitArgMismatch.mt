// MYT-602 (3): with explicit type arguments (`S::keep<Num>(x)`) the call was
// validated against the bare "S::keep" metadata, which generic statics did
// not have, so a Tag argument for the T = Num parameter compiled.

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

Bx<Num> b = S::keep<Num>(new Tag());
