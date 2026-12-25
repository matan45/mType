// MYT-751: a method built the object a second time.
class A {
    public constructor(int n) { print("n" + n); }
    public function m(): void { this(5); }
}
new A(1).m();
