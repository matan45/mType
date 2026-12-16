// MYT-552: an async target does not throw from invoke; it returns a Promise,
// and its rejection carries the original exception, not wrapped.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class Remote {
    public constructor() { }

    public function async fail(): Promise<Int> {
        throw new IllegalStateException("offline");
    }
}

Object[] none = new Object[0];
Method m = Class::forName("Remote").getMethod("fail", 0);
Object pending = m.invoke(new Remote(), none);
print("invoke returned");
try {
    Object never = await pending;
    print("FAIL: resolved");
} catch (InvocationTargetException e) {
    print("FAIL: wrapped");
} catch (IllegalStateException e) {
    print("rejection carries the original: " + e.getMessage());
}

// Expected output:
// invoke returned
// rejection carries the original: offline
