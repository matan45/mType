// MYT-608: an unqualified static call inside a class compiles as its
// qualified form `S::m(...)`: type arguments are inferred (or taken from an
// explicit `<Num>`), int arguments widen to float parameters, and a static
// inherited from a parent class is found. It used to compile under the bare
// name: `T` stayed unbound ("Type parameter 'T' is not bound") and an
// inherited static was "Function 'keep' not found".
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
    public constructor() {}
    public static function <T> keep(T x): Bx<T> { return new Bx<T>(x); }
    public static function <T> sameKind(T a, Object b): bool { return b isClassOf T; }
    public static function half(float x): float { return x / 2; }
    public static function run(): void {
        print(keep(new Num(5)).value.v);
        print(sameKind(new Num(1), new Num(2)));
        print(sameKind(new Tag(), new Num(2)));
        print(keep<Num>(new Num(3)).value.v);
        print(half(7));
    }
    public function inst(): bool { return sameKind(new Tag(), new Tag()); }
}

class Sub extends S {
    public constructor() {}
    public function go(): int { return keep(new Num(9)).value.v; }
}

S::run();
print(new S().inst());
print(new Sub().go());

// Expected output:
// 5
// true
// false
// 3
// 3.5
// true
// 9
