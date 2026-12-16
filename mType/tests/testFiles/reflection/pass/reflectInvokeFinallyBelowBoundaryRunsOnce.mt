// MYT-643: the finally block of a frame below a reflective call runs once,
// and the catch under it sees the exception. The frame with the finally is
// between the catch and Method.invoke, so it belongs to the code that made
// the native call: the reflective call's own handler search no longer
// reaches it.
// MYT-552: the target's exception arrives wrapped in InvocationTargetException
// (an Exception, so the catch still matches); its message names the cause.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";

class Counter {
    public static int finallyRuns = 0;
}

class Boomer {
    public constructor() { }

    public function boom(): void {
        throw new Exception("kaboom");
    }
}

function guarded(Method m, Object target, Object[] noArgs): void {
    try {
        m.invoke(target, noArgs);
    } finally {
        Counter::finallyRuns = Counter::finallyRuns + 1;
    }
}

Class cls = Class::forName("Boomer");
Method m = cls.getDeclaredMethod("boom", 0);
Object[] noArgs = new Object[0];
Object inst = cls.getDeclaredConstructor(0).newInstance(noArgs);

try {
    guarded(m, inst, noArgs);
    print("FAIL: no exception propagated");
} catch (Exception e) {
    print("caught: " + e.getMessage());
}
print("finally ran " + Counter::finallyRuns + " time(s)");

// Expected output:
// caught: Exception: kaboom
// finally ran 1 time(s)
