// MYT-544: Class.newInstance() runs a class's public no-argument
// constructor; an interface, array, primitive or type parameter cannot be
// instantiated and throws InstantiationException (an abstract class too).
import * from "../../lib/reflect/Class.mt";

interface Drawable { }
abstract class Shape { }
class Dot {
    public int x = 7;
}
class Holder<T> { }

Object made = Class::forName("Dot").newInstance();
print("Dot made: " + (made isClassOf Dot));

Class[] targets = [Class::forName("Drawable"), Class::forName("Dot[]"), Class::forName("int"),
                   Class::forName("Holder").getTypeParameters()[0], Class::forName("Shape")];
for (int i = 0; i < targets.length; i = i + 1) {
    try {
        Object _never = targets[i].newInstance();
        print("FAIL: " + targets[i].getName() + " was instantiated");
    } catch (InstantiationException e) {
        print(e.getMessage());
    }
}

// Expected output:
// Dot made: true
// Cannot instantiate interface: Drawable
// Cannot instantiate array class: Dot[]
// Cannot instantiate primitive type: int
// Cannot instantiate type parameter: T
// Cannot instantiate abstract class: Shape
