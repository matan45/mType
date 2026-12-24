class A { public constructor() {} public function m(): string { return "s"; } }
function twice(int n): int { return n * 2; }
class B extends A {
    public constructor() : super() { }
    public function f(): int { return twice(super.m()); }
}
print(new B().f());
