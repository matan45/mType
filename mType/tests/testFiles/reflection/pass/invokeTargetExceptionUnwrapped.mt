// MYT-538 pin: an exception thrown by a reflectively invoked method reaches
// the caller as itself, so `catch (IllegalStateException e)` matches.
// MYT-552 changes this on purpose: target exceptions get wrapped in
// InvocationTargetException, like Java and C#.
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
    print("caught IllegalStateException: " + e.getMessage());
} catch (Exception e) {
    print("FAIL: caught only as Exception");
}
print("done");

// Expected output:
// caught IllegalStateException: bad state
// done
