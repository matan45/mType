// MYT-550: a receiver that is not an instance of the method's declaring
// class throws IllegalArgumentException before the method runs.
import * from "../../lib/reflect/Class.mt";

class Target {
    public constructor() { }

    public function run(): string {
        return "ran";
    }
}

class Other {
    public constructor() { }
}

Object[] none = new Object[0];
Object result = Class::forName("Target").getMethod("run", 0).invoke(new Other(), none);
print("FAIL: " + result);
