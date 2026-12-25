// The `?` of a type argument tells two overloads apart: Box<A> and Box<A?>
// are two types. That of a parameter or of an array element does not (MYT-749).
class A { public constructor() { } }
class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}
class K {
    public constructor(Box<A> x) { print("new Box<A>"); }
    public constructor(Box<A?> x) { print("new Box<A?>"); }
    public function f(Box<A> x): string { return "Box<A>"; }
    public function f(Box<A?> x): string { return "Box<A?>"; }
}
function elements(A?[] x): int { return x.length; }

K k = new K(new Box<A>(new A()));
K other = new K(new Box<A?>(null));
print(k.f(new Box<A>(new A())));
print(other.f(new Box<A?>(null)));
print(elements(new A[2]));
print(elements([new A(), null, null]));
