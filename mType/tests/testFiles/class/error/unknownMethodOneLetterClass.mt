// Reported when compiling, as for any other class name.
class A {
}

function call(A a): void {
    a.nope();
}
print("unreachable");
