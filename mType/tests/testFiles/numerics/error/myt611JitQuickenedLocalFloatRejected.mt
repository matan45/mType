// MYT-611: the same quickened untyped local, given a Float after it was
// compiled: `float + int` on untyped values is the interpreter's error in
// both tiers, never an int result.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../support/Held.mt";

Int[] ints = [1, 2, 3];

function <T> sumPlus(T a): T {
    acc = keep<T>(a).as(new Same<T>()).get();
    for (int k = 0; k < 3; k = k + 1) {
        acc = acc + 1;
    }
    return acc;
}

int total = 0;
for (int i = 0; i < 300; i = i + 1) {
    total = total + (int) sumPlus(ints[i % 3]);
}
print(total);
print(sumPlus(new Float(1.5)));
