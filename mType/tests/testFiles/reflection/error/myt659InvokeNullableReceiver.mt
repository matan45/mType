// MYT-659: invoke on a receiver declared Method? is still a compile error
// (use `?.` or a null check), as for any method call.
import * from "../../lib/reflect/Class.mt";

class Target {
    public constructor() { }

    public function run(): int {
        return 1;
    }
}

function find(): Method? {
    return Class::forName("Target").getMethod("run", 0);
}

Object[] none = new Object[0];
Method? m = find();
Object result = m.invoke(new Target(), none);
print("FAIL: " + result);
