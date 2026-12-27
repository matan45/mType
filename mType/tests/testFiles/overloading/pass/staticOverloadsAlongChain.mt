// The static overloads of a class are its own and those of every class above it
// that no class between hides: f(Part) of Middle hides the f(Part?) of Base for
// Child too, although Child has no f(Part) itself.
class Part { public constructor() { } }
class Crate<T> { public constructor() { } }

class Base {
    public static function f(Part? part): string { return "base part"; }
    public static function f(int number): string { return "base int"; }
    public static function f(Crate<Part> crate): string { return "base crate"; }
    public static function <T> g(T value): string { return "base g"; }
}
class Between extends Base { }
class Middle extends Between {
    public static function f(Part part): string { return "middle part"; }
    public static function f(Crate<Part?> crate): string { return "middle open crate"; }
}
class Child extends Middle {
    public static function f(int number): string { return "child int"; }
    public static function <U> g(U value): string { return "child g"; }
}

print(Between::f(new Part()) + ", " + Between::f(null) + ", " + Between::f(1) + ", " + Between::g(new Part()));
print(Middle::f(new Part()) + ", " + Middle::f(1) + ", " + Middle::g(new Part()));
print(Middle::f(new Crate<Part>()) + ", " + Middle::f(new Crate<Part?>()));
print(Child::f(new Part()) + ", " + Child::f(1) + ", " + Child::g(new Part()));
print(Child::f(new Crate<Part>()) + ", " + Child::f(new Crate<Part?>()));
