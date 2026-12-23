class A {
}

function call(): void {
    A::nope();
}
print("unreachable");
