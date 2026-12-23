// MYT-541: reflection exceptions are RuntimeExceptions, so a catch of
// RuntimeException sees them; a bad argument (negative parameter count, a
// null class name) is an IllegalArgumentException.
import * from "../../lib/reflect/Class.mt";

class Target {
    public constructor() {
    }

    public function present(): int {
        return 1;
    }
}

Class cls = Class::forName("Target");

try {
    Method _m = cls.getMethod("absent", 0);
    print("FAIL: lookup returned");
} catch (RuntimeException e) {
    print("as RuntimeException: " + e.getMessage());
}

try {
    Method _m = cls.getMethod("present", -1);
    print("FAIL: negative count accepted");
} catch (IllegalArgumentException e) {
    print("negative count: " + e.getMessage());
}

try {
    // MYT-720: null does not compile into a string, so past forName's parameter.
    Class _c = __reflect_forNameMirror(null);
    print("FAIL: forName(null) returned");
} catch (IllegalArgumentException e) {
    print("null name: " + e.getMessage());
}

// Expected output:
// as RuntimeException: Method not found: absent
// negative count: __reflect_getMethodByArity requires paramCount to be non-negative
// null name: __reflect_forName requires className to be a string
