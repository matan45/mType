class A { public constructor() {} public function m(): void {} }
class B extends A {
    public constructor() : super() { }
    public function f(): void { int n = super.m(); }
}
new B().f();
