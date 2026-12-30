// MYT-553: Field.get reads a field of a value-class instance (a value
// object), public or, after setAccessible(true), private.
import * from "../../lib/reflect/Class.mt";

value class Vec {
    public int x;
    public int y;
    private int area;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
        this.area = x * y;
    }
}

Vec v = new Vec(3, 4);
Class cls = Class::forName("Vec");
print("x: " + cls.getField("x").get(v));
print("y: " + cls.getDeclaredField("y").get(v));
Field area = cls.getDeclaredField("area");
area.setAccessible(true);
print("area: " + area.get(v));

// Expected output:
// x: 3
// y: 4
// area: 12
