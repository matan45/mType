// MYT-750: an argument that may be null fits only a parameter that takes null.
class A { public constructor() { } }
function f(A x): string { return "A"; }
function f(Object? x): string { return "Object?"; }
class K {
    public A? field;
    public constructor() { }
    public function m(A x): string { return "A"; }
    public function m(Object? x): string { return "Object?"; }
    public static function s(A x): string { return "A"; }
    public static function s(Object? x): string { return "Object?"; }
}

A? none = null;
A? some = new A();
A a = new A();
K k = new K();
print(f(none) + " " + f(a) + " " + f(null));
print(k.m(none) + " " + k.m(a) + " " + k.m(k.field) + " " + k.m(null));
print(K::s(none) + " " + K::s(a));
if (some != null) { print(f(some) + " " + k.m(some)); }   // known not to be null here

// Expected output:
// Object? A Object?
// Object? A Object? Object?
// Object? A
// A A
