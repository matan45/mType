// MYT-743: the report of an exception that compiled code throws and nothing
// catches.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";

class Account {
    private int balance;
    public constructor(int balance) { this.balance = balance; }
    public function take(int amount): int {
        if (amount > this.balance) { throw new Exception("only " + this.balance + " left"); }
        this.balance = this.balance - amount;
        return this.balance;
    }
}
function pay(Account account, int amount): int { return account.take(amount) + 0; }

Account account = new Account(1000);
for (int i = 0; i < 300; i++) { pay(account, 3); }
print(pay(account, 101));
