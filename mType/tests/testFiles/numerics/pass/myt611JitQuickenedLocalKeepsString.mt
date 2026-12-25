// MYT-611: an untyped local that held ints while the interpreter ran keeps a
// string stored into it later, in JIT-compiled code. The interpreter quickens
// the local's loads and stores to their int forms after seeing ints; the JIT
// took that as the local's type and coerced every later value to an int, so
// "s" + 1 + 1 + 1 was 2 once `sumPlus` was compiled (it is "s111").
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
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
print(sumPlus(new String("s")));
print(sumPlus(ints[2]));

// Expected output:
// 1500
// s111
// 6
