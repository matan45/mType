// Arithmetic and ordering read the value of a box, so one that may be null needs
// a null check first. `==` and `!=` do not.

import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";

function size(Int? n): string {
    if (n == null) { return "none"; }
    return n < 10 ? "small" : "large";
}
print(size(null) + " " + size(new Int(3)) + " " + size(new Int(30)));

function sum(Int? a, Int? b): int {
    int total = 0;
    if (a != null && a > 0) { total += a; }
    if (b != null) { total = total + b * 2; }
    return a != null && b != null ? total + (a + b) : total;
}
print(sum(null, null) + " " + sum(new Int(1), null) + " " + sum(new Int(1), new Int(2)));

Int? count = new Int(1);
if (count != null) {
    count += 4;
    print(count);
}

function mark(String? s): string {
    if (s != null) { return (s + "!").getValue(); }
    return "nothing";
}
print(mark(null) + " " + mark(new String("a")));

// A string takes null as text, as before.
Int? none = null;
print("n = " + none);
