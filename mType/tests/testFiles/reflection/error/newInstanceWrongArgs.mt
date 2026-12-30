// MYT-551: constructor arguments are checked as Method.invoke's: one that
// does not fit throws IllegalArgumentException before the constructor runs.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";

class P {
    public constructor(int x) { }
}

Object[] args = new Object[1];
args[0] = new String("x");
Object made = Class::forName("P").getConstructor(1).newInstance(args);
print("FAIL: " + made);
