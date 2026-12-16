// MYT-550: an argument that is not assignable to its parameter throws
// IllegalArgumentException before the method runs.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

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

Object[] args = new Object[1];
args[0] = new Int(3);
Object result = Class::forName("Target").getMethod("take", 1).invoke(new Target(), args);
print("FAIL: " + result);
