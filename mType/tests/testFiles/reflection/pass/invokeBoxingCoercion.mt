// MYT-550: invoke converts an argument as a compiled call would: an Int
// unboxes to int, an int widens to float (an Int unboxes, then widens), an
// int boxes to Int, and a raw int passes to an Object parameter.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Array.mt";
import * from "../../lib/primitives/Int.mt";

class Calc {
    public constructor() { }

    public function twice(int x): int {
        return x * 2;
    }

    public function half(float x): float {
        return x / 2.0;
    }

    public function next(Int x): int {
        return x.getValue() + 1;
    }

    public function describe(Object o): string {
        return "object " + o;
    }
}

Calc c = new Calc();
Class cls = Class::forName("Calc");
Object[] one = new Object[1];

one[0] = new Int(20);
print("Int -> int: " + cls.getMethod("twice", 1).invoke(c, one));
int[] raw = [5, 41, 7];  // Array::get gives a raw int
one[0] = Array::get(raw, 0);
print("int -> float: " + cls.getMethod("half", 1).invoke(c, one));
one[0] = new Int(9);
print("Int -> float: " + cls.getMethod("half", 1).invoke(c, one));
one[0] = Array::get(raw, 1);
print("int -> Int: " + cls.getMethod("next", 1).invoke(c, one));
one[0] = Array::get(raw, 2);
print("int -> Object: " + cls.getMethod("describe", 1).invoke(c, one));

// Expected output:
// Int -> int: 40
// int -> float: 2.5
// Int -> float: 4.5
// int -> Int: 42
// int -> Object: object 7
