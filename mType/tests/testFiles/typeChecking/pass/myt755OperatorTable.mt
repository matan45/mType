// MYT-755: what the operators take. A box counts as the value it holds, a
// `T extends Int` as an Int; a text, or an object that is never a number, makes
// `+` join two texts; an Object is cast before it is counted with.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

class Point {
    public constructor() {}
    @Override
    public function toString(): string { return "P"; }
}

function <T extends Int> next(T a): int { return a + 1; }
function <T extends Float> half(T a): float { return a / 2.0; }
function <T extends Int> less(T a, T b): bool { return a < b && a <= 1 && -a < b; }
function <T> text(T a): string { return "" + a; }
function <T> sum(T a, T b): int { return (Int) a + (Int) b; }

function casts(Object o): string {
    return "" + ((Int) o + 1) + " " + ((Int) o).getValue() * 3 + " " + o + (o + "a") + (new Point() + o) + (o + new Point());
}

function bits(Int a, int b): string {
    int c = 12 & a;
    return "" + (a & b) + " " + (a | a) + " " + (b ^ a) + " " + (a << a) + " " + (256 >> a) + " " + ~a + " " + c;
}

function equal(Int a, Float b, Object o): string {
    return "" + (a == b) + " " + (a == 2) + " " + (a == 2.0) + " " + (b == 2) + " " + (o == a) + " " + (null == o);
}

function plus(int i, float f, Int a, Float b): string { return "" + +i + " " + +f + " " + (+a + 1) + " " + -+b; }

for (int round = 0; round < 300; round++) {
    string all = casts(new Int(2)) + "|" + next(new Int(4)) + " " + half(new Float(5.0)) + " " + less(new Int(1), new Int(2)) +
                 " " + text(new Int(7)) + " " + sum(new Int(2), new Int(3)) + "|" + bits(new Int(6), 3) + "|" +
                 equal(new Int(2), new Float(2.0), new Int(2)) + "|" + plus(5, 2.5, new Int(8), new Float(1.5));
    if (round % 299 == 0) { print(all); }
}
print(new Point() + 1);
print(+2.5);
