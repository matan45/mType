// A static method hides the one of the parent class whose parameters differ in
// a `?` only: f(Part) and f(Part?) are one signature. One inside a type
// argument makes another method.
class Part { public constructor() { } }
class Crate<T> { public constructor() { } }

class Base {
    public static function one(Part part): string { return "base"; }
    public static function two(Part? part): string { return "base"; }
    public static function all(Part?[] parts): string { return "base"; }
    public static function open(Crate<Part?> crate): string { return "base"; }
}
class Child extends Base {
    public static function one(Part? part): string { return "child"; }
    public static function two(Part part): string { return "child"; }
    public static function all(Part[] parts): string { return "child"; }
    public static function open(Crate<Part> crate): string { return "child"; }
}

print(Child::one(new Part()) + ", " + Child::one(null) + ", " + Child::two(new Part()) + ", " + Child::all([new Part()]));
print(Child::open(new Crate<Part>()) + ", " + Child::open(new Crate<Part?>()));
print(Base::one(new Part()) + ", " + Base::two(null));
