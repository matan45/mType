// MYT-553: an instance field read on a null receiver is an
// IllegalArgumentException (null is only for static fields).
import * from "../../lib/reflect/Class.mt";

class Box {
    public int n;

    public constructor() {
        this.n = 1;
    }
}

Object value = Class::forName("Box").getField("n").get(null);
print("FAIL: get returned " + value);

// Expected error: Cannot read instance field Box.n on null
