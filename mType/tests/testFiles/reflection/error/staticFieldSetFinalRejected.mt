// MYT-553 (D1): a static final field is never written by reflection, not
// even after setAccessible(true): its class initializer owns it.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Limits {
    public static final int MAX = 10;
}

Field max = Class::forName("Limits").getField("MAX");
max.setAccessible(true);
max.set(null, new Int(20));
print("FAIL: set returned");

// Expected error: Cannot modify static final field Limits.MAX
