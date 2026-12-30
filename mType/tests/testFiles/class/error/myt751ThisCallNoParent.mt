// MYT-751: the rule holds for a class without a parent too.
class A {
    public constructor() { print("a"); this(5); }
    public constructor(int n) { print("n" + n); }
}
new A();
