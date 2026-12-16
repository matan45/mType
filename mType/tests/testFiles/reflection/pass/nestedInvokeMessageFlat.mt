// MYT-552 (D3): a reflective call inside a reflectively invoked method wraps
// twice; the outer wrapper reuses the inner one's message (it does not grow
// with the depth) and its cause chain leads to the original exception.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class Inner {
    public constructor() { }

    public function boom(): void {
        throw new IllegalStateException("deep");
    }
}

class Outer {
    public constructor() { }

    public function call(): void {
        Object[] none = new Object[0];
        Class::forName("Inner").getMethod("boom", 0).invoke(new Inner(), none);
    }
}

Object[] none = new Object[0];
try {
    Class::forName("Outer").getMethod("call", 0).invoke(new Outer(), none);
} catch (InvocationTargetException e) {
    print("outer message: " + e.getMessage());
    Exception? inner = e.getCause();
    if (inner != null) {
        print("cause is a wrapper: " + (inner isClassOf InvocationTargetException));
        print("cause message: " + inner.getMessage());
        Exception? root = inner.getCause();
        if (root != null) {
            print("root: " + root.getClass().getName() + ": " + root.getMessage());
        }
    }
}

// Expected output:
// outer message: IllegalStateException: deep
// cause is a wrapper: true
// cause message: IllegalStateException: deep
// root: IllegalStateException: deep
