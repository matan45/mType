// MYT-551: an interface cannot be instantiated.
import * from "../../lib/reflect/Class.mt";

interface Drawable {
    function draw(): string;
}

Object made = Class::forName("Drawable").newInstance();
print("FAIL: " + made);
