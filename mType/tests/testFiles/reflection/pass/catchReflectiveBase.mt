// MYT-541: every reflective lookup failure is a ReflectiveOperationException,
// so one catch of the base type handles a missing class, field, method or
// constructor; toString() shows the concrete type.
import * from "../../lib/reflect/Class.mt";

class Plain {
    public constructor() {
    }
}

function describe(int which): string {
    Class cls = Class::forName("Plain");
    try {
        if (which == 0) {
            Field f = cls.getField("nope");
        }
        if (which == 1) {
            Method m = cls.getMethod("nope", 0);
        }
        if (which == 2) {
            Class missing = Class::forName("Nope");
        }
        if (which == 3) {
            Constructor c = cls.getConstructor(5);
        }
        return "FAIL: no exception";
    } catch (ReflectiveOperationException e) {
        return e.toString();
    }
}

for (int i = 0; i < 4; i = i + 1) {
    print(describe(i));
}

// Expected output:
// NoSuchFieldException: Field not found: nope
// NoSuchMethodException: Method not found: nope
// ClassNotFoundException: Class not found: Nope
// NoSuchMethodException: Constructor not found with 5 parameters
