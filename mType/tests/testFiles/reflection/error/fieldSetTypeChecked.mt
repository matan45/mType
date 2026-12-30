// MYT-553: Field.set checks the value against the field's declared type;
// a mismatch is an IllegalArgumentException and the field keeps its value.
// Replaces the pin setFieldWrongTypeSilent.mt (the write used to succeed).
import * from "../../lib/reflect/Class.mt";

class Tag {
    public string label;

    public constructor() {
        this.label = "x";
    }
}

class Box {
    public int n;

    public constructor() {
        this.n = 0;
    }
}

Box b = new Box();
Class::forName("Box").getField("n").set(b, new Tag());
print("FAIL: set returned");

// Expected error: Cannot set field Box.n of type int to Tag
