// MYT-610: with int -> float accepted for method arguments, an exact
// overload still wins: m(int) for an int, m(float) for a float, for instance
// and static methods.
class Pick {
    public constructor() {}
    public function m(int x): string { return "int"; }
    public function m(float x): string { return "float"; }
    public static function s(int x): string { return "int"; }
    public static function s(float x): string { return "float"; }
}

Pick p = new Pick();
print(p.m(1));
print(p.m(1.5));
print(Pick::s(2));
print(Pick::s(2.5));

// Expected output:
// int
// float
// int
// float
