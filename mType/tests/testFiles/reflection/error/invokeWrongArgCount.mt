// MYT-550: a wrong number of arguments throws IllegalArgumentException
// before the method runs.
import * from "../../lib/reflect/Class.mt";

class Target {
    public constructor() { }

    public function add(int a, int b): int {
        return a + b;
    }
}

Object[] args = new Object[3];
args[0] = 1;
args[1] = 2;
args[2] = 3;
Object result = Class::forName("Target").getMethod("add", 2).invoke(new Target(), args);
print("FAIL: " + result);
