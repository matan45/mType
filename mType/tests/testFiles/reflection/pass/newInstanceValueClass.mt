// MYT-551: a value class built through reflection is a value object, as
// `new` makes it.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

value class Vec {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }

    public function sum(): int {
        return this.x + this.y;
    }
}

Object[] args = new Object[2];
args[0] = new Int(3);
args[1] = new Int(4);
Object v = Class::forName("Vec").getConstructor(2).newInstance(args);
print("value object: " + v.getClass().isValueClass());
Object[] none = new Object[0];
print("sum: " + Class::forName("Vec").getMethod("sum", 0).invoke(v, none));
Vec typed = (Vec) v;
print("x: " + typed.x);

// Expected output:
// value object: true
// sum: 7
// x: 3
