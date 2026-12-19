// MYT-659 AC3: Method.invoke has no frame of its own any more. The stack
// trace of what the target throws names the target's frame at the line of
// the reflective call (where it named Method::invoke), and no Method::invoke.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
import * from "../../lib/primitives/String.mt";

class Worker {
    public constructor() { }

    public function run(): void {
        throw new IllegalStateException("boom");
    }
}

class Faulty {
    public constructor() {
        throw new IllegalStateException("ctor");
    }
}

function viaInvoke(): string {
    Object[] none = new Object[0];
    try {
        Class::forName("Worker").getMethod("run", 0).invoke(new Worker(), none);
    } catch (InvocationTargetException e) {
        Exception? cause = e.getCause();
        if (cause != null) {
            return cause.getStackTrace();
        }
    }
    return "";
}

function viaNewInstance(): string {
    Object[] none = new Object[0];
    try {
        Class::forName("Faulty").getConstructor(0).newInstance(none);
    } catch (InvocationTargetException e) {
        Exception? cause = e.getCause();
        if (cause != null) {
            return cause.getStackTrace();
        }
    }
    return "";
}

string invokeTrace = viaInvoke();
print("no Method::invoke frame: " + (invokeTrace.indexOf("Method::invoke") < 0));
// The line of the reflective call sits between the target's frame and the
// caller's (with no Method::invoke frame, it belongs to the target's).
int runAt = invokeTrace.indexOf("Worker::run (");
int lineAt = invokeTrace.indexOf("myt659StackTrace.mt:25:");
print("run frame at the invoke line: " + (runAt >= 0 && lineAt > runAt && lineAt < invokeTrace.indexOf("viaInvoke")));
print("caller frame kept: " + (invokeTrace.indexOf("viaInvoke") >= 0));
string ctorTrace = viaNewInstance();
print("no Constructor::newInstance frame: " + (ctorTrace.indexOf("Constructor::newInstance") < 0));
int ctorLineAt = ctorTrace.indexOf("myt659StackTrace.mt:38:");
print("constructor frame at the newInstance line: " + (ctorLineAt >= 0 && ctorLineAt < ctorTrace.indexOf("viaNewInstance")));

// Expected output:
// no Method::invoke frame: true
// run frame at the invoke line: true
// caller frame kept: true
// no Constructor::newInstance frame: true
// constructor frame at the newInstance line: true
