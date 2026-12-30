// MYT-659: a null receiver typed Method, Field or Constructor (a field
// nothing has set, a cast one) raises the NullPointerException a method call
// on null raises, with the same message, though the call now runs the native
// directly.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Target {
    public int count;

    public constructor() {
        this.count = 1;
    }

    public function run(): int {
        return 1;
    }
}

Object[] none = new Object[0];
Object[] one = new Object[1];
one[0] = new Int(5);
class Unset {
    public Method method;
    public Field field;
    public Constructor maker;
    public Object any;
}
Unset unset = new Unset();

try {
    unset.method.invoke(new Target(), none);
} catch (NullPointerException e) {
    print("invoke: " + e.getMessage());
}
try {
    unset.field.get(new Target());
} catch (NullPointerException e) {
    print("get: " + e.getMessage());
}
try {
    unset.field.set(new Target(), one[0]);
} catch (NullPointerException e) {
    print("set: " + e.getMessage());
}
try {
    unset.maker.newInstance(none);
} catch (NullPointerException e) {
    print("newInstance: " + e.getMessage());
}
Method cast = (Method) unset.any;
try {
    cast.invoke(new Target(), none);
} catch (NullPointerException e) {
    print("cast null invoke: " + e.getMessage());
}

// Expected output:
// invoke: Cannot call method 'invoke' on null object
// get: Cannot call method 'get' on null object
// set: Cannot call method 'set' on null object
// newInstance: Cannot call method 'newInstance' on null object
// cast null invoke: Cannot call method 'invoke' on null object
