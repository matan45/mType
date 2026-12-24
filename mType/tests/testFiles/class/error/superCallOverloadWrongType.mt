class A {
    public constructor() {}
    public function pick(int x): string { return "int"; }
    public function pick(string s): int { return 8; }
}
class B extends A {
    public constructor() : super() { }
    public function f(): int { int n = super.pick(1); return n; }
}
print(new B().f());
