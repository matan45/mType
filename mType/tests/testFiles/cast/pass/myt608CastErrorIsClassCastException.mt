// MYT-608: a failed cast raises a ClassCastException instance, so the catch
// variable is an exception object and getMessage() returns the cast message.
// Before the fix the catch variable held a bare String, and getMessage()
// failed with "cannot find field 'message' on class 'String'".
// Covers a (T) cast, a plain cast caught as ClassCastException, and a cast
// failing inside a JIT-compiled generic callee (compiled after 100 calls).
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class Animal { public constructor() {} }
class Dog extends Animal { public constructor() {} }
class Cat extends Animal { public constructor() {} }

function <T> asT(Object o): T {
    return (T) o;
}

try {
    print(asT<Dog>(new Cat()) == null);
} catch (Exception e) {
    print(e.getMessage());
}

Animal a = new Cat();
try {
    print(((Dog) a) == null);
} catch (ClassCastException e) {
    print(e.toString());
}

int ok = 0;
string last = "";
for (int r = 0; r < 300; r = r + 1) {
    Object o = new Dog();
    if (r == 299) { o = new Cat(); }
    try {
        if (asT<Dog>(o) != null) { ok = ok + 1; }
    } catch (Exception e) {
        last = e.getMessage();
    }
}
print(ok);
print(last);

// Expected output:
// Cannot cast Cat to Dog: incompatible types in inheritance hierarchy
// ClassCastException: Cannot cast Cat to Dog: incompatible types in inheritance hierarchy
// 299
// Cannot cast Cat to Dog: incompatible types in inheritance hierarchy
