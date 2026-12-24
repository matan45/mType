// The result of a method that returns such a class was assignable to any other.
class A { public constructor() { } }
class B { public constructor() { } }
class C {
    public constructor() { }
    public function make(): A { return new A(); }
}
B b = new C().make();
print(b != null);
