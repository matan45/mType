class A { public constructor() {} public function m(): string { return "s"; } }
class B extends A {
    public constructor() : super() { }
    public function m2(): int { return super.m(); }
}
print(new B().m2());
