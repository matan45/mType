// MYT-551: an abstract class's constructor cannot make an instance.
import * from "../../lib/reflect/Class.mt";

abstract class Shape {
    public constructor() { }
}

Object[] none = new Object[0];
Object made = Class::forName("Shape").getDeclaredConstructor(0).newInstance(none);
print("FAIL: " + made);
