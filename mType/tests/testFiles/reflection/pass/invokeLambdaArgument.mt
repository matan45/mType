// MYT-550: a lambda passes to a functional-interface parameter.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

interface IntFn {
    function apply(int x): int;
}

class Applier {
    public constructor() { }

    public function applyTwice(IntFn f, int x): int {
        return f.apply(f.apply(x));
    }
}

IntFn addThree = x -> x + 3;
Object[] args = new Object[2];
args[0] = addThree;
args[1] = new Int(1);
Method m = Class::forName("Applier").getMethod("applyTwice", 2);
print("applyTwice: " + m.invoke(new Applier(), args));

// Expected output:
// applyTwice: 7
