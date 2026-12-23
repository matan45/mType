// Reflectively invoking a method with the wrong number of arguments must
// throw. MYT-550: the binder checks the count before the call and raises
// IllegalArgumentException ("Adder.add(int, int) takes 2 argument(s), got 1").

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";
import * from "../../lib/reflect/Constructor.mt";

class Adder {
    public constructor() { }
    public function add(int a, int b): int {
        return a + b;
    }
}

Class cls = Class::forName("Adder");
Constructor ctor = cls.getDeclaredConstructor(0);
Adder inst = (Adder) ctor.newInstance(new Object[0]);

Method add = cls.getDeclaredMethod("add", 2);
Object[] onlyOne = new Object[1];
onlyOne[0] = new Int(5);
Object result = add.invoke(inst, onlyOne);
print("FAIL: invoke with 1 arg of 2-arg method returned " + result);
