// MYT-743: an exception the run time raises, not a `throw`, has a stack trace
// too (it was empty), and a `throw` of the caught object starts a new one.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Dog {
    public constructor() {}
    public function bark(): int { return 1; }
}
class Kennel {
    public Dog dog; public static function first(Kennel k): int { return k.dog.bark(); }
}
function open(): int { return Kennel::first(new Kennel()); }
function again(): int {
    try {
        return open();
    } catch (Exception e) {
        throw e;
    }
}

try { open(); } catch (NullPointerException e) { print(e.getMessage()); print(e.getStackTrace()); }
try { again(); } catch (Exception e) { print(e.getStackTrace()); }
print("done");
