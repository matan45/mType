// MYT-541: Class::forName failures are ClassNotFoundException — a missing
// class, a missing class nested in a type argument, and a malformed name —
// and ClassNotFoundException is now a ReflectiveOperationException.
import * from "../../lib/reflect/Class.mt";

class Box<T> {
    public T value;

    public constructor(T v) {
        this.value = v;
    }
}

function tryForName(string name): string {
    try {
        Class c = Class::forName(name);
        return "FAIL: resolved " + c.getName();
    } catch (ClassNotFoundException e) {
        return e.getMessage();
    }
}

print(tryForName("Missing"));
print(tryForName("Box<Missing>"));
print(tryForName("Box<"));

try {
    Class _c = Class::forName("AlsoMissing");
    print("FAIL: resolved");
} catch (ReflectiveOperationException e) {
    print("as base: " + e.toString());
}

// Expected output:
// Class not found: Missing
// Class not found: Missing
// Invalid type name: unbalanced angle brackets in 'Box<'
// as base: ClassNotFoundException: Class not found: AlsoMissing
