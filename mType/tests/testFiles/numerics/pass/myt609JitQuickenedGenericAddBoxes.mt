// MYT-609: a generic `+` on untyped values (see Held.mt) that ran 300
// times with Int boxes is quickened by the interpreter to an int add, and the
// function is JIT-compiled. Compiled, it is still the generic op: Float boxes
// unwrap to floats and add as floats, as in the interpreter. The JIT used to
// compile the quickened int add and unbox the floats as ints (it crashed).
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
print(plus(new Float(1.5), new Float(2.25)));
print(plus(new Int(7), new Int(8)));

// Expected output:
// 45150
// 3.75
// 15
