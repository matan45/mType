// MYT-608: a single-letter class name is a class, not a type parameter, in
// overload resolution (only an undeclared letter that names no class is).
class A {
    public constructor() {}
}

class B {
    public constructor() {}
}

function f(A a): string { return "A"; }
function f(B b): string { return "B"; }

print(f(new A()));
print(f(new B()));

// Expected output:
// A
// B
