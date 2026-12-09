// MYT-643: an exception nobody catches, thrown by a method reached through
// Method.invoke, is reported where it was thrown (in boom()). The reflective
// call's handler search now stops at the call and leaves the caller's frames
// on the stack. (Its trace is pinned by ScriptApiNativeTestSuite_NestedUnwind.)
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";

class Boomer {
    public constructor() { }

    public function boom(): void {
        throw new Exception("uncaught kaboom");
    }
}

Class cls = Class::forName("Boomer");
Method m = cls.getDeclaredMethod("boom", 0);
Object[] noArgs = new Object[0];
Object inst = cls.getDeclaredConstructor(0).newInstance(noArgs);
m.invoke(inst, noArgs);
print("not reached");
