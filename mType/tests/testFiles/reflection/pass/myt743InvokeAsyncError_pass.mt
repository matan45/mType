// MYT-743: an async method called through Method.invoke that fails with an error
// of the run time rejects with a RuntimeException: the plain message, and a
// stack trace that starts at the place of the error.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

class Compare {
    public constructor() {}
    public function async atLeast(String a, String b): Promise<Bool> {
        string left = a.toString();
        return new Bool(left >= b.toString());
    }
}

Object[] two = new Object[2];
two[0] = new String("a");
two[1] = new String("b");
Method method = Class::forName("Compare").getMethod("atLeast", 2);
Object pending = method.invoke(new Compare(), two);
try {
    Object never = await pending;
    print("FAIL: resolved");
} catch (RuntimeException e) {
    print(e.getMessage());
    print(e.getStackTrace());
}
print("done");
