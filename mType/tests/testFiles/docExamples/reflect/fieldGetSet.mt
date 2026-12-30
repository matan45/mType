import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Account {
    private int balance;
    public final int id;

    public constructor(int id) {
        this.id = id;
        this.balance = 10;
    }
}

Account account = new Account(1);
Class c = Class::forName("Account");
Field balance = c.getDeclaredField("balance");
balance.setAccessible(true);          // private: setAccessible(true) first
balance.set(account, new Int(25));    // the Int unboxes into the int field
print(balance.get(account));          // 25

Field id = c.getField("id");
id.setAccessible(true);               // an instance final needs it too
id.set(account, new Int(2));
print(id.get(account));               // 2
