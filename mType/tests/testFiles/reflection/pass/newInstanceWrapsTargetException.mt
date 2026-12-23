// MYT-552: an exception a constructor throws (through Constructor.newInstance
// or Class.newInstance) arrives wrapped in InvocationTargetException. The
// target's own IllegalArgumentException is not mistaken for one of
// reflection's (a catch for IllegalArgumentException does not match).
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";

class Fragile {
    public constructor(int x) {
        if (x < 0) {
            throw new IllegalArgumentException("negative: " + x);
        }
    }
}

class Grumpy {
    public constructor() {
        throw new Exception("no instances today");
    }
}

Object[] arg = new Object[1];
arg[0] = new Int(0 - 1);
try {
    Object never = Class::forName("Fragile").getConstructor(1).newInstance(arg);
    print("FAIL: built " + never);
} catch (IllegalArgumentException e) {
    print("FAIL: caught as IllegalArgumentException");
} catch (InvocationTargetException e) {
    print("Constructor.newInstance: " + e.getMessage());
}
try {
    Object never = Class::forName("Grumpy").newInstance();
    print("FAIL: built " + never);
} catch (InvocationTargetException e) {
    Exception? cause = e.getCause();
    if (cause != null) {
        print("Class.newInstance cause: " + cause.getMessage());
    }
}

// Expected output:
// Constructor.newInstance: IllegalArgumentException: negative: -1
// Class.newInstance cause: no instances today
