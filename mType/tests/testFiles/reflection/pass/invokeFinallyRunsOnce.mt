// MYT-552 AC3: with the target's exception wrapped, `finally` blocks in the
// target and in the caller each run exactly once per call.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class Counters {
    public static int targetFinally = 0;
    public static int callerFinally = 0;
    public static int caught = 0;
}

class Worker {
    public constructor() { }

    public function run(): void {
        try {
            throw new IllegalStateException("x");
        } finally {
            Counters::targetFinally = Counters::targetFinally + 1;
        }
    }
}

Object[] none = new Object[0];
Method m = Class::forName("Worker").getMethod("run", 0);
for (int i = 0; i < 3; i = i + 1) {
    try {
        m.invoke(new Worker(), none);
    } catch (InvocationTargetException e) {
        Counters::caught = Counters::caught + 1;
    } finally {
        Counters::callerFinally = Counters::callerFinally + 1;
    }
}
print("caught: " + Counters::caught);
print("target finally: " + Counters::targetFinally);
print("caller finally: " + Counters::callerFinally);

// Expected output:
// caught: 3
// target finally: 3
// caller finally: 3
