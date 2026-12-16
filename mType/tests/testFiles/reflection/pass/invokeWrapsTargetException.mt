// MYT-552 AC1: catch (InvocationTargetException) around invoke receives the
// wrapper; getCause() is the very object the target threw, with its own
// message and stack trace; the wrapper is a ReflectiveOperationException.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class Holder {
    public static Exception? last = null;
}

class Worker {
    public constructor() { }

    public function run(): void {
        IllegalStateException e = new IllegalStateException("boom");
        Holder::last = e;
        throw e;
    }
}

Object[] none = new Object[0];
Method m = Class::forName("Worker").getMethod("run", 0);
try {
    m.invoke(new Worker(), none);
    print("FAIL: no exception");
} catch (InvocationTargetException e) {
    print("message: " + e.getMessage());
    print("a ReflectiveOperationException: " + (e isClassOf ReflectiveOperationException));
    Exception? cause = e.getCause();
    if (cause != null) {
        print("cause is the thrown object: " + (cause == Holder::last));
        print("cause type: " + cause.getClass().getName());
        print("cause message: " + cause.getMessage());
        print("cause has a stack trace: " + (cause.getStackTrace() != ""));
        print("wrapper keeps the cause's trace: " + (e.getStackTrace() == cause.getStackTrace()));
    }
    print("same as getTargetException: " + (e.getTargetException() == e.getCause()));
}

// Expected output:
// message: IllegalStateException: boom
// a ReflectiveOperationException: true
// cause is the thrown object: true
// cause type: IllegalStateException
// cause message: boom
// cause has a stack trace: true
// wrapper keeps the cause's trace: true
// same as getTargetException: true
