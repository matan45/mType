// MYT-611: `(Child) parentInstance` throws ClassCastException in JIT-compiled
// code as in the interpreter, and agrees with isClassOf. `asChild` is
// compiled after 100 calls; every third call passes a plain Parent.
import * from "../../lib/exceptions/Exception.mt";

class Parent {
    public constructor() {}
}

class Child extends Parent {
    public int n;
    public constructor() { this.n = 7; }
}

function asChild(Parent p): Child {
    return (Child) p;
}

Parent child = new Child();
Parent parent = new Parent();
int cast = 0;
int failed = 0;
int agreed = 0;
string last = "";
for (int r = 0; r < 3000; r = r + 1) {
    Parent p = child;
    if (r % 3 == 0) { p = parent; }
    bool isChild = p isClassOf Child;
    bool castOk = false;
    try {
        Child c = asChild(p);
        cast = cast + c.n;
        castOk = true;
    } catch (Exception e) {
        failed = failed + 1;
        last = e.getMessage();
    }
    if (isChild == castOk) { agreed = agreed + 1; }
}
print(cast);
print(failed);
print(agreed);
print(last);

// Expected output:
// 14000
// 1000
// 3000
// Cannot cast Parent to Child: incompatible types in inheritance hierarchy
