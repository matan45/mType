// MYT-550: null passes only to a parameter declared `?` (D4); here the
// parameter is not nullable, so invoke throws IllegalArgumentException
// before the method runs.
import * from "../../lib/reflect/Class.mt";

class Label {
    public string text;

    public constructor(string text) {
        this.text = text;
    }
}

class Target {
    public constructor() { }

    public function take(Label l): string {
        return "ran";
    }
}

// A new Object[] holds null in every element.
Object[] args = new Object[1];
Object result = Class::forName("Target").getMethod("take", 1).invoke(new Target(), args);
print("FAIL: " + result);
