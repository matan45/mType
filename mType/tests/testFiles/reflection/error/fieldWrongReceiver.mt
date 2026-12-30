// MYT-553: the receiver must be an instance of the field's declaring class;
// another object is an IllegalArgumentException (no field is created on it).
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Box {
    public int n;

    public constructor() {
        this.n = 1;
    }
}

class Other {
    public constructor() { }
}

Class::forName("Box").getField("n").set(new Other(), new Int(2));
print("FAIL: set returned");

// Expected error: Receiver of type Other is not an instance of Box (Box.n)
