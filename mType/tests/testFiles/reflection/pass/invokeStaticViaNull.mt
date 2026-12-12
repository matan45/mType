// MYT-538 canary for MYT-550: Method.invoke(null, args) runs a static method,
// like Java. Today it does not compile (invoke's instance parameter is not
// nullable), the native rejects a null receiver, and invokeMethod searches
// instance methods only. Only the raw __reflect_invokeStaticMethod works.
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
