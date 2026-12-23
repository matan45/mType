import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Calc {
    public function add(int a, int b): int {
        return a + b;
    }

    public static function twice(int x): int {
        return x * 2;
    }
}

Class c = Class::forName("Calc");
Object[] args = new Object[2];
args[0] = new Int(2);
args[1] = new Int(3);
print(c.getMethod("add", 2).invoke(new Calc(), args));   // 5
Object[] one = new Object[1];
one[0] = new Int(21);
print(c.getMethod("twice", 1).invoke(null, one));        // 42: static, null receiver
