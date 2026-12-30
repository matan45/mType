// MYT-551: Class.newInstance() runs the no-argument constructor (its body
// and the field initializers), a class's implicit constructor too, and a
// closed generic's keeps its type arguments.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Counter {
    public static int made = 0;
    public int start = 5;
    public string tag;

    public constructor() {
        Counter::made = Counter::made + 1;
        this.tag = "built";
    }
}

class Plain {
    public int x = 3;
}

class Holder<T> {
    public constructor() {
    }
}

Counter c = (Counter) Class::forName("Counter").newInstance();
print("constructor ran: " + Counter::made + " " + c.tag);
print("field initializer: " + c.start);
Plain p = (Plain) Class::forName("Plain").newInstance();
print("implicit constructor: " + p.x);
Object h = Class::forName("Holder<Int>").newInstance();
print("closed: " + h.getClass().getName());

// Expected output:
// constructor ran: 1 built
// field initializer: 5
// implicit constructor: 3
// closed: Holder<Int>
