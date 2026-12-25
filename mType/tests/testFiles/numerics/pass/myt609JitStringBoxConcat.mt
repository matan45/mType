// MYT-609: a generic `+` on a String box and an int concatenates in JIT code
// as in the interpreter ("s1"). The JIT's generic op only concatenated when
// an operand was a raw string ("Invalid binary operation"; it used to crash).
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../support/Held.mt";

function <T> cat(T a): T {
    return keep<T>(a).as(new Same<T>()).get() + 1;
}

Object? last = null;
for (int i = 0; i < 300; i = i + 1) {
    last = cat(new String("s"));
}
print(last);

// Expected output:
// s1
