// MYT-544: isValueClass() is true for a `value class` — the stdlib boxes
// (Int, String) and the script's own — and false for an ordinary class,
// an interface and a primitive.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

value class Money {
    public int cents;
    public constructor(int cents) {
        this.cents = cents;
    }
}

class Wallet { }
interface Payable { }

print("Int: " + Class::forName("Int").isValueClass());
print("String: " + Class::forName("String").isValueClass());
print("Money: " + Class::forName("Money").isValueClass());
print("Wallet: " + Class::forName("Wallet").isValueClass());
print("Payable: " + Class::forName("Payable").isValueClass());
print("int: " + Class::forName("int").isValueClass());
print("Money[]: " + Class::forName("Money[]").isValueClass());

// Expected output:
// Int: true
// String: true
// Money: true
// Wallet: false
// Payable: false
// int: false
// Money[]: false
