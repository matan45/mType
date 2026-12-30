// MYT-551 (D2): a constructor of a closed generic checks its arguments
// against the type arguments: a string is not an Int for Holder<Int>.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Holder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }
}

Object[] args = new Object[1];
args[0] = new String("x");
Object made = Class::forName("Holder<Int>").getConstructor(1).newInstance(args);
print("FAIL: " + made);
