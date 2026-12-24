// Every argument was accepted for a parameter of a class named with one letter.
class A { public constructor() { } }
class B { public constructor() { } }
class H {
    public A a;
    public constructor(A a) { this.a = a; }
}
print(new H(new B()).a != null);
