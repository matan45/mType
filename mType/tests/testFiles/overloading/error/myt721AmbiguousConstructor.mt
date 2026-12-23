class A { }
class Pick {
    public constructor(A a, Object b) { }
    public constructor(Object a, A b) { }
}
new Pick(new A(), new A());
