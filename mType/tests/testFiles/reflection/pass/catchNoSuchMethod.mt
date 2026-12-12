// MYT-538 canary for MYT-541: a failed member lookup is catchable from script.
// Today the lookup natives throw a C++ RuntimeException, which no script catch
// matches, and the script ends. (Class::forName failures already are
// catchable: they go through throwUserException.)
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";

class Target {
    public constructor() { }

    public function present(): void { }
}

Class cls = Class::forName("Target");
try {
    Method m = cls.getDeclaredMethod("absent", 0);
    print("FAIL: lookup returned");
} catch (Exception e) {
    print("caught lookup failure");
}
print("done");

// Expected output:
// caught lookup failure
// done
