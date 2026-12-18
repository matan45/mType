// MYT-553: null is stored only in a field declared `?`.
import * from "../../lib/reflect/Class.mt";

class Label {
    public constructor() { }
}

class Box {
    public Label label;

    public constructor() {
        this.label = new Label();
    }
}

Class::forName("Box").getField("label").set(new Box(), null);
print("FAIL: set returned");

// Expected error: Cannot set field Box.label of type Label to null
