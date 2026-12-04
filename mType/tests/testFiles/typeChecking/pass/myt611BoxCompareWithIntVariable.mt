// MYT-611: an Int or Float box compares with an int or float variable, as it
// already did with a literal (`a < 6`). `a < i` used to be rejected ("cannot
// apply 'operator' to object and int"): the operation was validated before
// the box operand was converted to the primitive it is compared as. The
// result is a bool in either operand order, in a loop and in a function
// compiled by the JIT.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

function below(Int limit, int v): bool { return v < limit; }
function atLeast(Float limit, int v): bool { return v >= limit; }

Int a = 5;
int i = 6;
float f = 5.5;
print(a < i);
print(i < a);
print(a <= i);
print(a >= i);
print(a > i);
print(a < f);
Float b = 2.5;
print(b < i);
print(b > f);

int hits = 0;
for (int r = 0; r < 3000; r = r + 1) {
    if (a < r) { hits = hits + 1; }
}
print(hits);

int n = 0;
for (int r = 0; r < 300; r = r + 1) {
    if (below(new Int(100), r)) { n = n + 1; }
    if (atLeast(new Float(250.5), r)) { n = n + 1000; }
}
print(n);

// Expected output:
// true
// false
// true
// false
// false
// true
// true
// false
// 2994
// 49100
