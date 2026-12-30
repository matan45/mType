// MYT-553: Field.get / Field.set in a loop long enough for OSR and the JIT;
// instance and static fields, the same results in both tiers.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Point {
    public int x;
    public static int hits = 0;

    public constructor() {
        this.x = 0;
    }
}

Point p = new Point();
Class cls = Class::forName("Point");
Field x = cls.getField("x");
Field hits = cls.getField("hits");
Object[] raw = new Object[1];
int sum = 0;
for (int i = 0; i < 5000; i = i + 1) {
    raw[0] = new Int(i);
    x.set(p, raw[0]);
    hits.set(null, raw[0]);
    sum = sum + (int) x.get(p) + p.x + (int) hits.get(null) + Point::hits;
}
print("sum: " + sum);
print("last: " + p.x + " " + Point::hits);

// Expected output:
// sum: 49990000
// last: 4999 4999
