// MYT-544: Class.isInstance(Object?) is the isClassOf test for every kind:
// value objects (before MYT-544 only OBJECT-tagged values could be
// instances), interfaces implemented anywhere up the hierarchy, Object, and
// null (never an instance).
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

value class Point {
    public int x;
    public int y;
    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

interface Shape { }
class Base implements Shape { }
class Square extends Base { }

Point p = new Point(1, 2);
print("Point isInstance(point): " + Class::forName("Point").isInstance(p));
print("Object isInstance(point): " + Class::forName("Object").isInstance(p));
print("Shape isInstance(point): " + Class::forName("Shape").isInstance(p));
print("Shape isInstance(square): " + Class::forName("Shape").isInstance(new Square()));
print("Base isInstance(square): " + Class::forName("Base").isInstance(new Square()));
print("Square isInstance(base): " + Class::forName("Square").isInstance(new Base()));
Int boxed = new Int(5);
print("Int isInstance(Int): " + Class::forName("Int").isInstance(boxed));
print("Point isInstance(null): " + Class::forName("Point").isInstance(null));
print("Point is class of p: " + (p isClassOf Point));

// Expected output:
// Point isInstance(point): true
// Object isInstance(point): true
// Shape isInstance(point): false
// Shape isInstance(square): true
// Base isInstance(square): true
// Square isInstance(base): false
// Int isInstance(Int): true
// Point isInstance(null): false
// Point is class of p: true
