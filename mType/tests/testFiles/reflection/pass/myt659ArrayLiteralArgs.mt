// MYT-659: an array literal passed as invoke's or newInstance's argument
// array is still typed by the parameter (Object[]), as for the method call.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Pair {
    public int a;
    public int b;

    public constructor(int a, int b) {
        this.a = a;
        this.b = b;
    }

    public function sum(int x, int y): int {
        return this.a + this.b + x + y;
    }
}

Class cls = Class::forName("Pair");
Object made = cls.getConstructor(2).newInstance([new Int(1), new Int(2)]);
Object result = cls.getMethod("sum", 2).invoke(made, [new Int(3), new Int(4)]);
print("sum: " + result);

// Expected output:
// sum: 10
