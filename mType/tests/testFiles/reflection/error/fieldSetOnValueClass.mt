// MYT-553: a field of a value-class instance cannot be written through
// reflection: value objects are copied, so the write would be lost.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

value class Vec {
    public int x;

    public constructor(int x) {
        this.x = x;
    }
}

Vec v = new Vec(1);
Class::forName("Vec").getField("x").set(v, new Int(2));
print("FAIL: set returned");

// Expected error: Cannot set field Vec.x on a value object
