// MYT-541: the fallback chain. This script calls the reflection natives
// directly and imports only RuntimeException, so NoSuchFieldException and
// ReflectiveOperationException are not loaded: the failure arrives as the
// nearest loaded ancestor, RuntimeException, with the intended class name in
// front of the message.
import * from "../../lib/exceptions/RuntimeException.mt";

class Holder {
    public int present;

    public constructor() {
        this.present = 1;
    }
}

int classHandle = __reflect_forName("Holder");
try {
    int _fieldHandle = __reflect_getField(classHandle, "nope", false);
    print("FAIL: lookup returned");
} catch (RuntimeException e) {
    print("caught: " + e.getMessage());
}

// Expected output:
// caught: NoSuchFieldException: Field not found: nope
