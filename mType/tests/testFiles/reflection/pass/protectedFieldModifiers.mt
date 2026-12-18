// MYT-553: a protected field is reported as protected. Reflection has no
// caller context, so reading or writing it needs setAccessible(true).
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Account {
    protected int balance;

    public constructor() {
        this.balance = 10;
    }

    public function current(): int {
        return this.balance;
    }
}

Account account = new Account();
Field balance = Class::forName("Account").getDeclaredField("balance");
print("isProtected: " + balance.isProtected());
print("isPublic: " + balance.isPublic());
print("isPrivate: " + balance.isPrivate());
print("modifier bit: " + Modifier::isProtected(balance.getModifiers()));

try {
    Object _value = balance.get(account);
    print("FAIL: get returned");
} catch (IllegalAccessException e) {
    print("get: " + e.getMessage());
}

try {
    balance.set(account, new Int(20));
    print("FAIL: set returned");
} catch (IllegalAccessException e) {
    print("set: " + e.getMessage());
}

balance.setAccessible(true);
balance.set(account, new Int(20));
print("after setAccessible: " + balance.get(account) + " " + account.current());

// Expected output:
// isProtected: true
// isPublic: false
// isPrivate: false
// modifier bit: true
// get: Cannot access protected field. Call setAccessible(true) first.
// set: Cannot access protected field. Call setAccessible(true) first.
// after setAccessible: 20 20
