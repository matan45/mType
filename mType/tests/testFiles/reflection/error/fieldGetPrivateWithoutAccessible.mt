// MYT-553: reading a private field without setAccessible(true) is an
// IllegalAccessException.
import * from "../../lib/reflect/Class.mt";

class Vault {
    private int secret;

    public constructor() {
        this.secret = 1;
    }
}

Object value = Class::forName("Vault").getDeclaredField("secret").get(new Vault());
print("FAIL: get returned " + value);

// Expected error: Cannot access private field. Call setAccessible(true) first.
