// MYT-609: a call that returns void has no value, so it cannot initialize
// a type-inferred local (Java rejects `var x = voidCall();`).
function nothing(): void {
}

function f(): void {
    x = nothing();
}

f();
