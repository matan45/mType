// MYT-553 (D1): an instance final field cannot be written without
// setAccessible(true).
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Box {
    public final int id;

    public constructor() {
        this.id = 1;
    }
}

Box b = new Box();
Class::forName("Box").getField("id").set(b, new Int(2));
print("FAIL: set returned");

// Expected error: Cannot modify final field Box.id. Call setAccessible(true) first.
