// MYT-538 pin, flipped on purpose by MYT-552: an exception thrown by a
// reflectively invoked method arrives wrapped in InvocationTargetException,
// as in Java and C#, so a `catch` for the target's own type around invoke no
// longer matches; getCause() is what the target threw.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class Worker {
    public constructor() { }

    public function run(): void {
        throw new IllegalStateException("bad state");
    }
}

Class cls = Class::forName("Worker");
Method m = cls.getDeclaredMethod("run", 0);
Object[] noArgs = new Object[0];
Object inst = cls.getDeclaredConstructor(0).newInstance(noArgs);
try {
    m.invoke(inst, noArgs);
    print("FAIL: no exception");
} catch (IllegalStateException e) {
    print("FAIL: caught as the target's own type");
} catch (InvocationTargetException e) {
    print("caught InvocationTargetException: " + e.getMessage());
    Exception? cause = e.getCause();
    if (cause != null) {
        print("cause: " + cause.getMessage());
    }
}
print("done");

// Expected output:
// caught InvocationTargetException: IllegalStateException: bad state
// cause: bad state
// done
