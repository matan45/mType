class A { public constructor() {} public function m(): int { return 3; } }
class B extends A {
    public constructor() : super() { }
    public function f(): bool { bool b = super.m(); return b; }
}
print(new B().f());
