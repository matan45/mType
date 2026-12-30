// MYT-647: awaiting Method.invoke of an async method in a hot loop gives the
// value on every iteration, with and without the JIT.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Counter {
    public int base;

    public constructor(int base) {
        this.base = base;
    }

    public function async next(int i): Promise<Int> {
        return new Int(this.base + i);
    }
}

Method next = Class::forName("Counter").getMethod("next", 1);
Counter counter = new Counter(1);
Object[] arg = new Object[1];
int sum = 0;
for (int i = 0; i < 600; i = i + 1) {
    arg[0] = new Int(i);
    Object v = await next.invoke(counter, arg);
    Int iv = (Int) v;
    sum = sum + iv.getValue();
}
print("sum: " + sum);

// Expected output:
// sum: 180300
