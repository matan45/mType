// MYT-609: `x = null;` has no type to infer, so it is rejected, as Java
// rejects `var x = null;`. Declare the local with a nullable type instead.
function f(): void {
    x = null;
}

f();
