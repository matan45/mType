// A T is no String. A function with such a parameter was checked, a method was
// not: it ran with an Int in the place of the String.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Shop {
    public constructor() { }
    public function take(String s): string { return "S" + s; }
    public function <T> go(T x): string { return this.take(x); }
}
print(new Shop().go<Int>(5));
