// ERROR: f(A) and f(A?) are one method, as they are one function.
class A { public constructor() { } }
class K {
    public constructor() { }
    public function f(A x): string { return "A"; }
    public function f(A? x): string { return "A?"; }
}
print(new K().f(new A()));
