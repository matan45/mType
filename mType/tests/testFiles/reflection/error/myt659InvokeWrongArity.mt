// MYT-659: a call of invoke with the wrong number of arguments is still a
// compile error, as for any method call.
import * from "../../lib/reflect/Class.mt";

class Target {
    public constructor() { }

    public function run(): int {
        return 1;
    }
}

Method m = Class::forName("Target").getMethod("run", 0);
Object result = m.invoke(new Target());
print("FAIL: " + result);
