// MYT-609: the same rule in JIT-compiled code: a generic `+` on Object
// parameters, compiled after 300 calls with Int boxes, fails when it meets
// an Int and a Float ("ADD requires operands of the same numeric type"),
// as the interpreter does.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";

function plus(Object a, Object b): Object {
    return a + b;
}

int total = 0;
for (int i = 0; i < 300; i = i + 1) {
    total = total + (int) plus(new Int(i), new Int(1));
}
print(total);
print(plus(new Int(1), new Float(2.5)));
