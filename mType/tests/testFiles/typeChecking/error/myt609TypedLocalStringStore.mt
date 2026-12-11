// MYT-609: every store to a variable is checked against its declared type,
// primitives included: `int x = 1; x = "s";` used to compile.
function f(): void {
    int x = 1;
    x = "s";
}

f();
