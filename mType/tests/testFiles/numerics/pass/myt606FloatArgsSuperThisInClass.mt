// MYT-606: an int argument for a float parameter is a float on the call
// paths that used to compile arguments untyped: `super(...)` and `this(...)`
// constructor calls, `super.m(...)`, and unqualified static and instance
// calls inside the class. A float prints 1e+06 where the int 1000000 would
// print 1000000.
class Base {
    public float r;
    public constructor(float r) { this.r = r; }
    public function show(float x): void { print(x); }
}

class Child extends Base {
    public constructor() : super(2) {}
    public function viaSuper(): void { super.show(1000000); }
}

class Twice {
    public float v;
    public constructor(float v) { this.v = v; }
    public constructor() { this(3); }
    public static function report(float x): void { print(x); }
    public function each(float x): void { print(x); }
    public function run(): void {
        report(1000000);
        each(2000000);
    }
}

Child c = new Child();
print(c.r > 1.5);
c.viaSuper();
Twice t = new Twice();
print(t.v / 2);
t.run();

// Expected output:
// true
// 1e+06
// 1.5
// 1e+06
// 2e+06
