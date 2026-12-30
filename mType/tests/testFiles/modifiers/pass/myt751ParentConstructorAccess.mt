// MYT-751: what stays allowed: a protected constructor of the parent, an own
// private constructor through this(...) or in a factory.
class Base {
    private constructor() { print("Base()"); }
    protected constructor(int n) { print("Base(" + n + ")"); }
    public static function make(): Base { return new Base(); }
}
class Kid extends Base {
    private constructor(int a, int b) : super(a + b) { print("Kid(" + a + "," + b + ")"); }
    public constructor() { this(1, 2); print("Kid()"); }
    public static function of(int n): Kid { return new Kid(n, n); }
}
Base::make();
new Kid();
Kid::of(4);
