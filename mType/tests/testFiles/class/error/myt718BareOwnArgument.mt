// MYT-718: a bare own call as the argument of another method.
class A {
    public constructor() {}
    public function m(): string { return "s"; }
    public function twice(int n): int { return n * 2; }
    public function f(): int { return this.twice(m()); }
}

print(new A().f());
