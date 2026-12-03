// MYT-608: arguments of an unqualified static call inside a class are checked
// like those of `S::f(...)`. `f("s")` against `f(int)` used to compile and
// print "s".
class S {
    public static function f(int x): int { return x; }
    public static function run(): void { print(f("s")); }
}

S::run();
