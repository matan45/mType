// MYT-611: a method called on a primitive (`x.toString()` on an int) boxes
// the receiver in JIT-compiled code as in the interpreter. The compiled call
// used to read its receiver from the boxed operand stack, where a primitive
// has no value, and failed with "JIT: cannot call method 'toString'". Each
// function is compiled after 100 calls.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

function twice(int x): int { return x.getValue() + x.getValue(); }
function isBelow(int x, int y): bool { return (x < y).getValue(); }
function text(int x): string { return x.toString(); }
function half(float x): float { return x.getValue() / 2.0; }

int n = 0;
int below = 0;
float halves = 0.0;
string last = "";
for (int r = 0; r < 300; r = r + 1) {
    n = n + twice(r);
    if (isBelow(r, 100)) { below = below + 1; }
    last = text(r);
    halves = halves + half(4.0);
}
print(n);
print(below);
print(last);
print(halves);

// Expected output:
// 89700
// 100
// 299
// 600
