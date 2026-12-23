// MYT-558: closed views in a hot loop (past OSR in the JIT tier): lookups
// through getClass() of a Box<Int>, Field.set and Method.invoke with the
// substituted checks, and a caught rejection on the last iteration. The
// totals match in both tiers.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

class Box<T> {
    public T value;

    public constructor(T value) {
        this.value = value;
    }

    public function get(): T {
        return this.value;
    }
}

function run(int rounds): int {
    Box<Int> box = new Box<Int>(new Int(0));
    Object[] none = new Object[0];
    Object[] bad = new Object[1];
    bad[0] = new String("x");
    int total = 0;
    int rejected = 0;
    for (int i = 0; i < rounds; i = i + 1) {
        Class view = box.getClass();
        view.getField("value").set(box, new Int(i));
        Object got = view.getMethod("get", 0).invoke(box, none);
        Int boxed = (Int) got;
        total = total + boxed.getValue();
        if (i == rounds - 1) {
            try {
                view.getField("value").set(box, bad[0]);
            } catch (IllegalArgumentException e) {
                rejected = rejected + 1;
            }
        }
    }
    return total + rejected;
}

print("total: " + run(5000));
print("view type: " + new Box<Int>(new Int(1)).getClass().getField("value").getType().getName());

// Expected output:
// total: 12497501
// view type: Int
