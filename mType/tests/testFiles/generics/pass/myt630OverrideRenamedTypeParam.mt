// MYT-630 item 1: a subclass override that renames a method type parameter
// (not in its parameter types) sees the explicit type argument of a call made
// through a base-typed receiver; the argument was staged under the base
// method's name.
class Dog { public constructor() { } }
class Cat { public constructor() { } }

class Base {
    public constructor() { }
    public function <T> accepts(Object value): string {
        return "base " + (value isClassOf T);
    }
}
class Sub extends Base {
    public constructor() : super() { }
    public function <A> accepts(Object value): string {
        return "sub " + (value isClassOf A);
    }
}

Base b = new Sub();
print(b.accepts<Dog>(new Dog()));
print(b.accepts<Cat>(new Dog()));
Base plain = new Base();
print(plain.accepts<Dog>(new Dog()));

// Expected output:
// sub true
// sub false
// base true
