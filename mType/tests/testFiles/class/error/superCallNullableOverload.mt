class Num { public int v = 1; public constructor() {} }
class A {
    public constructor() {}
    public function pick(int x): Num { return new Num(); }
    public function pick(string s): Num? { return null; }
}
class B extends A {
    public constructor() : super() { }
    public function f(): int { return super.pick(1).v + super.pick("s").v; }
}
print(new B().f());
