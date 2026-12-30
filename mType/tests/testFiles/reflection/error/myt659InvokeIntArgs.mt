// MYT-659: an argument that does not fit invoke's Object[] parameter is
// still a compile error, as for any method call.
import * from "../../lib/reflect/Class.mt";

class Target {
    public constructor() { }

    public function run(): int {
        return 1;
    }
}

Method m = Class::forName("Target").getMethod("run", 0);
Object result = m.invoke(new Target(), 5);
print("FAIL: " + result);
