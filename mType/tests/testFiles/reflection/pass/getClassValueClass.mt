// MYT-547: getClass() on a value object returns its value class (it used to
// fail: the value object was not an ObjectInstance). Calling getClass() does
// not change the value.
import * from "../../lib/reflect/Class.mt";

value class Vec {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

Vec v = new Vec(1, 2);
Class c = v.getClass();
print("class: " + c.getName() + " isValueClass=" + c.isValueClass());
print("same as forName: " + (c == Class::forName("Vec")));
print("value unchanged: " + v.x + "," + v.y);

// Expected output:
// class: Vec isValueClass=true
// same as forName: true
// value unchanged: 1,2
