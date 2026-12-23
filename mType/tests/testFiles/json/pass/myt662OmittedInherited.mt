// MYT-662: an omitted private field of a superclass.
import * from "../../lib/json/Json.mt";

class Account {
    private int balance;
    public constructor() { this.balance = 100; }
    public function deposit(int n): int { this.balance += n; return this.balance; }
}

class Savings extends Account {
    public float rate;
    public constructor() : super() { this.rate = 0.5; }
}

Savings s = Json::deserializeAs("{\"rate\": 1.5}", "Savings");
print(s.deposit(5));
print(s.rate);
