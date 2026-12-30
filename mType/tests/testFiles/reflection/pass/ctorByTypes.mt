// MYT-551: Class.getConstructor(Class[]) finds the constructor whose
// parameter types are exactly these; the declared types round trip; no
// match throws NoSuchMethodException; the arity form throws
// IllegalArgumentException when two constructors have that many parameters.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Point {
    public string how;

    public constructor(int x) {
        this.how = "int " + x;
    }

    public constructor(string s) {
        this.how = "string " + s;
    }

    public constructor(int x, int y) {
        this.how = "pair " + (x + y);
    }
}

Class cls = Class::forName("Point");
Class[] intType = [Class::forName("int")];
Class[] stringType = [Class::forName("string")];
Class[] pairTypes = [Class::forName("int"), Class::forName("int")];

Object[] one = new Object[1];
one[0] = new Int(4);
Point a = (Point) cls.getConstructor(intType).newInstance(one);
print(a.how);
one[0] = new String("s");
Point b = (Point) cls.getConstructor(stringType).newInstance(one);
print(b.how);
Object[] two = new Object[2];
two[0] = new Int(1);
two[1] = new Int(2);
Constructor pair = cls.getConstructor(pairTypes);
Point c = (Point) pair.newInstance(two);
print(c.how);
print("round trip: " + (cls.getConstructor(pair.getParameterTypes()) == pair));

Class[] floatType = [Class::forName("float")];
try {
    Constructor never = cls.getConstructor(floatType);
    print("FAIL: found " + never.getParameterCount());
} catch (NoSuchMethodException e) {
    print(e.getMessage());
}
try {
    Constructor never = cls.getConstructor(1);
    print("FAIL: found " + never.getParameterCount());
} catch (IllegalArgumentException e) {
    print(e.getMessage());
}

// Expected output:
// int 4
// string s
// pair 3
// round trip: true
// Constructor not found: Point(float)
// Constructor of Point is ambiguous: Point(int), Point(string). Use getConstructor(Class[]) to pick one.
