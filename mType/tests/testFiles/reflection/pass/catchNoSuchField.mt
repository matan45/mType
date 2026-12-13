// MYT-541: a failed field lookup throws NoSuchFieldException, catchable by its
// own type. lib/reflect imports the exception classes, so the script needs no
// import of its own. A non-public field asked for through getField() is "no
// such field" too (Java's rule); getDeclaredField() still finds it.
import * from "../../lib/reflect/Class.mt";

class Holder {
    public int present;
    private int secret;

    public constructor() {
        this.present = 1;
        this.secret = 2;
    }
}

Class cls = Class::forName("Holder");

try {
    Field _missing = cls.getField("absent");
    print("FAIL: getField returned");
} catch (NoSuchFieldException e) {
    print("getField: " + e.getMessage());
}

try {
    Field _missingDeclared = cls.getDeclaredField("absent");
    print("FAIL: getDeclaredField returned");
} catch (NoSuchFieldException e) {
    print("getDeclaredField: " + e.getMessage());
}

try {
    Field _hidden = cls.getField("secret");
    print("FAIL: getField found a private field");
} catch (NoSuchFieldException e) {
    print("not public: " + e.getMessage());
}

Field found = cls.getDeclaredField("secret");
print("declared lookup still works: " + found.getName());

// Expected output:
// getField: Field not found: absent
// getDeclaredField: Field not found: absent
// not public: Field secret is not public. Use getDeclaredField() instead.
// declared lookup still works: secret
