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

// So does one in a text that begins with an object or a number.
class Label {
    public String? text = null;
    public constructor() {}
    public function add(float f): string {
        if (this.text != null) { this.text += f; }
        return "" + this.text;
    }
}
function count(String? s, int n): string { return s == null ? "none" : s + n; }
Label label = new Label();
print(count(null, 1) + " " + count(new String("a"), 1) + " " + label.add(0.5));
label.text = new String("t");
print(label.add(0.5));

// A string takes null as text, as before.
Int? none = null;
print("n = " + none);
String? text = none == null ? null : new String("some");
print(text + label.add(1.5) + text + 1);
