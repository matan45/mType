// MYT-602 (3): a generic static call without type arguments (`S::keep(x)`)
// becomes a FunctionCallNode named "S::keep", whose metadata had no type
// parameters: T was never bound, so nothing was inferred or checked, and
// `isClassOf T` in the callee failed with "Type parameter 'T' is not bound".
// T is now inferred from the arguments, including from a T[] argument.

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
    public static function <T> sameKind(Object o, T witness): bool { return o isClassOf T; }
    public static function <T> first(T[] xs): T { return xs[0]; }
}

Bx<Num> b = S::keep(new Num(3));
print(b.value.v);
print(S::sameKind(new Num(1), new Num(2)));
print(S::sameKind(new Tag(), new Num(2)));
Num[] xs = new Num[1];
xs[0] = new Num(7);
Num f = S::first(xs);
print(f.v);

// Expected output:
// 3
// true
// false
// 7
