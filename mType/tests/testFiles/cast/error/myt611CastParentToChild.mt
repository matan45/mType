// MYT-611: a cast to a subclass fails when the object is only an instance of
// the parent. It used to succeed whenever the target extends the object's
// class, while `p isClassOf Child` already answered false.
class Parent {
    public constructor() {}
}

class Child extends Parent {
    public int n;
    public constructor() { this.n = 7; }
}

Parent p = new Parent();
print(p isClassOf Child);
Child c = (Child) p;
print(c.n);
