// MYT-750: `x isClassOf A` is a bool, also as the argument of an overloaded call.
class A { public constructor() { } }
function f(bool x): string { return "bool"; }
function f(string x): string { return "string"; }
class K {
    public string made;
    public constructor(bool x) { this.made = "bool"; }
    public constructor(string x) { this.made = "string"; }
    public function m(bool x): string { return "bool"; }
    public function m(int x): string { return "int"; }
}
Object a = new A();
print(f(a isClassOf A) + " " + f(!(a isClassOf A)) + " " + f(a isClassOf A && true));
K k = new K(a isClassOf A);
print(k.made + " " + k.m(a isClassOf K));

// Expected output:
// bool bool bool
// bool bool
