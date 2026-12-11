// MYT-612: type inference and the compiler agree on arithmetic with boxes.
// An Int or Float box facing a number (or a box of the other class) is
// unboxed, so `intVar + boxedInt` is an int: it was inferred as an Int (the
// Int overload of describe was picked) while the compiler emitted an int add,
// and `boxedFloat * 4` failed at run time ("MUL requires operands of the same
// numeric type"). Two boxes of one class still call the box method.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";

function describe(int v): string { return "int " + v; }
function describe(Int v): string { return "Int " + v.getValue(); }

function sum(int n, Int step): int {
    int total = 0;
    for (int i = 0; i < n; i = i + 1) {
        x = i + step;
        total = total + x;
    }
    return total;
}

function go(): void {
    Int boxed = new Int(2);
    Float half = new Float(0.5);
    int i = 40;
    print(describe(i + boxed));
    print(describe(boxed + boxed));
    z = half * 4;
    float w = z + 1.0;
    print(w);
    q = new Int(3) + half;
    print(q);
    print(sum(3000, boxed));
}

go();

// Expected output:
// int 42
// Int 4
// 3
// 3.5
// 4504500
