// The result of a box's method called on a primitive has the declared type:
// `-3.5 - "ab".length()` had an untyped right side and failed when it ran.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/String.mt";

function size(string s): float { return 0.5 + s.length(); }
function typed(string s): string { return "string"; }
function typed(int n): string { return "int"; }
function typed(float f): string { return "float"; }

string text = "abcd";
print(-3.5 - ("ab".length() - 1));
print(1.5 + text.length());
print(size("abc"));
print(typed("ab".length()) + " " + typed("ab".getValue()) + " " + typed(7.getValue()) + " " + typed(text.length()));
float half = text.length();
print(half / 8);
float sum = 0.0;
for (int i = 0; i < 3000; i++) { sum = sum + "ab".length() * 0.5; }
print(sum);
