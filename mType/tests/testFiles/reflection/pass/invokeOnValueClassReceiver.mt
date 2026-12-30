// MYT-538 canary for MYT-550: Method.invoke on a value-class instance runs the
// method on it. Today the native requires an OBJECT receiver and a value
// object is not one ("requires instance to be an object").
import * from "../../lib/reflect/Class.mt";

value class Vec {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }

    public function sum(): int {
        return this.x + this.y;
    }
}

Vec v = new Vec(3, 4);
Method m = Class::forName("Vec").getDeclaredMethod("sum", 0);
Object[] noArgs = new Object[0];
print("sum via reflection: " + m.invoke(v, noArgs));

// Expected output:
// sum via reflection: 7
