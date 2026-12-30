// MYT-659 AC3: Method.invoke, Field.get / set and Constructor.newInstance
// compile to their natives (no wrapper frame); every error they raise keeps
// its type and message: IllegalArgumentException and IllegalAccessException
// before the target runs, InvocationTargetException around what it throws.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class Target {
    public int count;
    private int secret;
    public static final int LIMIT = 3;

    public constructor() {
        this.count = 0;
        this.secret = 7;
    }

    public function add(int a, int b): int {
        return a + b;
    }

    public function fail(): void {
        throw new IllegalStateException("boom");
    }

    private function hidden(): int {
        return 0;
    }
}

class Exploding {
    public constructor() {
        throw new IllegalStateException("bad constructor");
    }
}

class Other {
    public constructor() { }
}

Class cls = Class::forName("Target");
Object[] none = new Object[0];
Object[] bad = new Object[2];
bad[0] = new String("x");
bad[1] = new Int(4);
Object[] three = new Object[3];
three[0] = new Int(1);
three[1] = new Int(2);
three[2] = new Int(3);

try {
    cls.getMethod("add", 2).invoke(new Target(), three);
} catch (IllegalArgumentException e) {
    print("invoke arity: " + e.getMessage());
}
try {
    cls.getMethod("add", 2).invoke(new Other(), none);
} catch (IllegalArgumentException e) {
    print("invoke receiver: " + e.getMessage());
}
try {
    cls.getDeclaredMethod("hidden", 0).invoke(new Target(), none);
} catch (IllegalAccessException e) {
    print("invoke access: " + e.getMessage());
}
try {
    cls.getMethod("fail", 0).invoke(new Target(), none);
} catch (InvocationTargetException e) {
    print("invoke wrapped: " + e.getMessage());
}
try {
    cls.getField("count").get(new Other());
} catch (IllegalArgumentException e) {
    print("get receiver: " + e.getMessage());
}
try {
    cls.getDeclaredField("secret").get(new Target());
} catch (IllegalAccessException e) {
    print("get access: " + e.getMessage());
}
try {
    cls.getField("count").set(new Target(), bad[0]);
} catch (IllegalArgumentException e) {
    print("set value: " + e.getMessage());
}
try {
    cls.getField("LIMIT").set(null, bad[1]);
} catch (IllegalAccessException e) {
    print("set static final: " + e.getMessage());
}
try {
    Class::forName("Exploding").getConstructor(0).newInstance(none);
} catch (InvocationTargetException e) {
    print("newInstance wrapped: " + e.getMessage());
}
try {
    Class::forName("Other").getConstructor(0).newInstance(three);
} catch (IllegalArgumentException e) {
    print("newInstance arity: " + e.getMessage());
}

// Expected output:
// invoke arity: Target.add(int, int) takes 2 argument(s), got 3
// invoke receiver: Receiver of type Other is not an instance of Target (Target.add(int, int))
// invoke access: Cannot invoke non-public method 'hidden' without setting accessible to true
// invoke wrapped: IllegalStateException: boom
// get receiver: Receiver of type Other is not an instance of Target (Target.count)
// get access: Cannot access private field. Call setAccessible(true) first.
// set value: Cannot set field Target.count of type int to String
// set static final: Cannot modify static final field Target.LIMIT
// newInstance wrapped: IllegalStateException: bad constructor
// newInstance arity: new Other() takes 0 argument(s), got 3
