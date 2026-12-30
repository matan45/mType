// MYT-550: exact invocation in a hot loop gives the same answers in both
// tiers (every test runs with and without the JIT; 20000 iterations reach
// OSR): the override runs for each receiver, each same-arity overload runs
// itself, and a static method runs on a null receiver.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";

class Shape {
    public int side;

    public constructor(int side) {
        this.side = side;
    }

    public function area(): int {
        return this.side * this.side;
    }

    public function weigh(int x): int {
        return x;
    }

    public function weigh(string s): int {
        return 1000;
    }

    public static function twice(int x): int {
        return x * 2;
    }
}

class Square extends Shape {
    public constructor(int side) : super(side) {
    }

    public function area(): int {
        return this.side * this.side + 1;
    }
}

Class cls = Class::forName("Shape");
Method area = cls.getMethod("area", 0);
Method twice = cls.getMethod("twice", 1);
Class[] intType = [Class::forName("int")];
Class[] stringType = [Class::forName("string")];
Method weighInt = cls.getMethod("weigh", intType);
Method weighString = cls.getMethod("weigh", stringType);

Shape base = new Shape(3);
Shape square = new Square(3);
Object[] none = new Object[0];
Object[] number = new Object[1];
Object[] text = new Object[1];
text[0] = new String("w");

int areaSum = 0;
int weighSum = 0;
int staticSum = 0;
for (int i = 0; i < 20000; i = i + 1) {
    Object receiver = base;
    if (i % 2 == 1) {
        receiver = square;
    }
    areaSum = areaSum + (int) area.invoke(receiver, none);

    number[0] = new Int(i % 10);
    if (i % 4 == 0) {
        weighSum = weighSum + (int) weighString.invoke(receiver, text);
    } else {
        weighSum = weighSum + (int) weighInt.invoke(receiver, number);
    }
    staticSum = staticSum + (int) twice.invoke(null, number);
}

print("area sum: " + areaSum);
print("weigh sum: " + weighSum);
print("static sum: " + staticSum);

// Expected output:
// area sum: 190000
// weigh sum: 5070000
// static sum: 180000
