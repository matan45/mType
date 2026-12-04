// MYT-612: a call to a void function or method has no value; using one where
// a value is needed is a compile error (it compiled and produced null).
function quiet(): void { }
function value(): int {
    return quiet();
}

print(value());
