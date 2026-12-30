// MYT-541: reading, writing or invoking a private member without
// setAccessible(true) throws IllegalAccessException, catchable by its own
// type; after setAccessible(true) the same calls succeed.
import * from "../../lib/reflect/Class.mt";

class Vault {
    private int secret;

    private constructor() {
        this.secret = 99;
    }

    public static function open(): Vault {
        return new Vault();
    }

    private function hidden(): int {
        return 42;
    }
}

Vault vault = Vault::open();
Class cls = Class::forName("Vault");
Field secretField = cls.getDeclaredField("secret");
Method hiddenMethod = cls.getDeclaredMethod("hidden", 0);
Constructor ctor = cls.getDeclaredConstructor(0);
Object[] noArgs = new Object[0];

try {
    Object _value = secretField.get(vault);
    print("FAIL: get returned");
} catch (IllegalAccessException e) {
    print("get: " + e.getMessage());
}

try {
    // The access check fails before any write, so the value is never stored.
    secretField.set(vault, vault);
    print("FAIL: set returned");
} catch (IllegalAccessException e) {
    print("set: " + e.getMessage());
}

try {
    Object _result = hiddenMethod.invoke(vault, noArgs);
    print("FAIL: invoke returned");
} catch (IllegalAccessException e) {
    print("invoke: " + e.getMessage());
}

try {
    Object _made = ctor.newInstance(noArgs);
    print("FAIL: newInstance returned");
} catch (IllegalAccessException e) {
    print("newInstance: " + e.getMessage());
}

secretField.setAccessible(true);
hiddenMethod.setAccessible(true);
print("after setAccessible: " + secretField.get(vault) + " " + hiddenMethod.invoke(vault, noArgs));

// Expected output:
// get: Cannot access private field. Call setAccessible(true) first.
// set: Cannot access private field. Call setAccessible(true) first.
// invoke: Cannot invoke non-public method 'hidden' without setting accessible to true
// newInstance: Cannot invoke non-public constructor without setting accessible to true
// after setAccessible: 99 42
