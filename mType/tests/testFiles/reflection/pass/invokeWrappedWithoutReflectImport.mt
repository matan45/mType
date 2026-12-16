// MYT-552: a script that calls the reflection natives without importing
// lib/reflect has no InvocationTargetException class: the target's own
// exception propagates as it was thrown.
import * from "../../lib/exceptions/IllegalStateException.mt";

class Worker {
    public constructor() { }

    public function run(): void {
        throw new IllegalStateException("raw");
    }
}

int cls = __reflect_forName("Worker");
int method = __reflect_getMethodByArity(cls, "run", 0, true);
Worker w = new Worker();
int[] none = new int[0];
try {
    __reflect_invokeMethod(w, method, none, true);
    print("FAIL: no exception");
} catch (IllegalStateException e) {
    print("original propagates: " + e.getMessage());
}

// Expected output:
// original propagates: raw
