// MYT-538 pin: a class whose instance fields are all int gets equals and
// hashCode synthesized by the compiler (StructuralEqualitySynthesisPass).
// getDeclaredMethods() lists only the methods the source declares.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Point {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }

    public function sum(): int {
        return this.x + this.y;
    }
}

// Uses the synthesized equals so the optimizer keeps it.
print("structural equals: " + new Point(1, 2).equals(new Point(1, 2)));
Method[] methods = Class::forName("Point").getDeclaredMethods();
print("declared count: " + methods.length);
for (int i = 0; i < methods.length; i = i + 1) {
    print("declared: " + methods[i].getName());
}

// Expected output:
// structural equals: true
// declared count: 1
// declared: sum
