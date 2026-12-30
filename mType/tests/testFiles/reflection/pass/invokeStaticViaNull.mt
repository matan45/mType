// MYT-538 canary for MYT-550 (fixed): Method.invoke(null, args) runs a static
// method, like Java. (It did not compile before MYT-550, and only the raw
// __reflect_invokeStaticMethod worked; MYT-555 removed that native.)
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class MathUtil {
    public static function add(Int a, Int b): Int {
        return new Int(a.getValue() + b.getValue());
    }
}

Method m = Class::forName("MathUtil").getDeclaredMethod("add", 2);
Object[] args = new Object[2];
args[0] = new Int(10);
args[1] = new Int(20);
print("static via null: " + m.invoke(null, args));

// Expected output:
// static via null: 30
