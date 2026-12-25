// MYT-743: an async method called through Method.invoke that fails with an error
// of the run time rejects with a RuntimeException: the plain message, and a
// stack trace that starts at the place of the error.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

class Divider {
    public constructor() {}
    public function async rest(Float a, Float b): Promise<Float> {
        float left = a.getValue();
        return new Float(left % b.getValue());
    }
}

Object[] two = new Object[2];
two[0] = new Float(1.5);
two[1] = new Float(0.0);
Method method = Class::forName("Divider").getMethod("rest", 2);
Object pending = method.invoke(new Divider(), two);
try {
    Object never = await pending;
    print("FAIL: resolved");
} catch (RuntimeException e) {
    print(e.getMessage());
    print(e.getStackTrace());
}
print("done");
