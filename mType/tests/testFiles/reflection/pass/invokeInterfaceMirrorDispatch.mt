// MYT-550: a Method looked up on an interface runs each receiver's
// implementation (dispatch by the interface method's signature).
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

interface Shape {
    function area(): int;
    function scaled(int factor): int;
}

class Square implements Shape {
    public int side;

    public constructor(int side) {
        this.side = side;
    }

    public function area(): int {
        return this.side * this.side;
    }

    public function scaled(int factor): int {
        return this.area() * factor;
    }
}

class Rect implements Shape {
    public int w;
    public int h;

    public constructor(int w, int h) {
        this.w = w;
        this.h = h;
    }

    public function area(): int {
        return this.w * this.h;
    }

    public function scaled(int factor): int {
        return this.area() * factor + 1;
    }
}

Object[] none = new Object[0];
Object[] two = new Object[1];
two[0] = new Int(2);
Class shape = Class::forName("Shape");
Method area = shape.getMethod("area", 0);
Method scaled = shape.getMethod("scaled", 1);
print("declared by: " + area.getDeclaringClass().getName());
print("Square area: " + area.invoke(new Square(3), none));
print("Rect area: " + area.invoke(new Rect(2, 5), none));
print("Square scaled: " + scaled.invoke(new Square(3), two));
print("Rect scaled: " + scaled.invoke(new Rect(2, 5), two));

// Expected output:
// declared by: Shape
// Square area: 9
// Rect area: 10
// Square scaled: 18
// Rect scaled: 21
