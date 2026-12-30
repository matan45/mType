// MYT-550: invoke(null, ...) runs a static method; for an instance method a
// null receiver throws IllegalArgumentException.
import * from "../../lib/reflect/Class.mt";

class Target {
    public constructor() { }

    public function run(): string {
        return "ran";
    }
}

Object[] none = new Object[0];
Object result = Class::forName("Target").getMethod("run", 0).invoke(null, none);
print("FAIL: " + result);
