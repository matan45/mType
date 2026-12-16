// MYT-551: a non-public constructor needs setAccessible(true); Class.
// newInstance() on a class whose no-argument constructor is private throws
// IllegalAccessException, and on one without such a constructor
// InstantiationException (Java).
import * from "../../lib/reflect/Class.mt";

class Secret {
    public string how;

    private constructor() {
        this.how = "private constructor";
    }

    public static function make(): Secret {
        return new Secret();
    }
}

class OnlyArgs {
    public constructor(int x) {
    }
}

Object[] none = new Object[0];
Constructor ctor = Class::forName("Secret").getDeclaredConstructor(0);
try {
    Object never = ctor.newInstance(none);
    print("FAIL: built " + never);
} catch (IllegalAccessException e) {
    print("without setAccessible: " + e.getMessage());
}
ctor.setAccessible(true);
Secret s = (Secret) ctor.newInstance(none);
print("with setAccessible: " + s.how);

try {
    Object never = Class::forName("Secret").newInstance();
    print("FAIL: built " + never);
} catch (IllegalAccessException e) {
    print("Class.newInstance, private: " + e.getMessage());
}
try {
    Object never = Class::forName("OnlyArgs").newInstance();
    print("FAIL: built " + never);
} catch (InstantiationException e) {
    print("Class.newInstance, none: " + e.getMessage());
}

// Expected output:
// without setAccessible: Cannot invoke non-public constructor without setting accessible to true
// with setAccessible: private constructor
// Class.newInstance, private: Cannot invoke non-public constructor without setting accessible to true
// Class.newInstance, none: Class OnlyArgs has no constructor without parameters
