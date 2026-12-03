// MYT-609: a type-inferred local keeps its initializer's type, so storing a
// string into an inferred int is rejected (it used to be accepted).
function f(): void {
    x = 2;
    x = "s";
}

f();
