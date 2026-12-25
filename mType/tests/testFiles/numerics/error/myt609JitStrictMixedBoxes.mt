// MYT-609: the same rule in JIT-compiled code: a generic `+` on untyped
// values, compiled after 300 calls with Int boxes, fails when it meets
// an Int and a Float ("ADD requires operands of the same numeric type"),
// as the interpreter does.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../support/Held.mt";

function <T> plus(T a, T b): T {
    return keep<T>(a).as(new Same<T>()).get() + keep<T>(b).as(new Same<T>()).get();
}

int total = 0;
for (int i = 0; i < 300; i = i + 1) {
    total = total + (int) plus(new Int(i), new Int(1));
}
print(total);
Object one = new Int(1);
Object half = new Float(2.5);
print(plus(one, half));
