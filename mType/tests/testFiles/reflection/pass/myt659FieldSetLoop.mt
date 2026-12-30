// MYT-659: Field.set as a statement in a hot loop (both tiers, OSR): the
// native's result is popped as the method call's was, and every write lands.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Counter {
    public int value;

    public constructor() {
        this.value = 0;
    }
}

function fill(Field f, Counter c, int n): int {
    int total = 0;
    Object[] slot = new Object[1];
    for (int i = 0; i < n; i = i + 1) {
        slot[0] = new Int(i);
        f.set(c, slot[0]);
        total = total + (int) f.get(c);
    }
    return total;
}

Field value = Class::forName("Counter").getField("value");
Counter c = new Counter();
int total = 0;
for (int round = 0; round < 4; round = round + 1) {
    total = total + fill(value, c, 5000);
}
print("total: " + total);
print("last: " + c.value);

// Expected output:
// total: 49990000
// last: 4999
