// The parts of an interpolated string are joined as text, whatever they are:
// two numbers side by side are not added. A `+` inside a hole is still one.
import { Int } from "../../lib/primitives/Int.mt";
import { Float } from "../../lib/primitives/Float.mt";
import { String } from "../../lib/primitives/String.mt";

int a = 1;
int b = 2;
float f = 1.5;
bool yes = true;
Int boxA = new Int(3);
Int boxB = new Int(4);
int[] numbers = [1, 2];

print($"{a}{b}");
print($"{a}{b}{a}");
print($"{a + b}{a + b}");
print($"{a + b}");
print($"{1}{2}");
print($"{boxA}{boxB}");
print($"{boxA + boxB}");
print($"{a}{boxA}{f}");
print($"{f}{f}");
print($"{yes}{yes}{f}");
print($"{new Float(2.5)}{boxA}");
print($"{numbers}{numbers}");
print($"{a}{b}".length());

function join(int x, int y): string {
    return $"{x}{y}";
}
function joinBoxes(Int x, Int y): string {
    return $"{x}{y}";
}
string last = "";
int length = 0;
for (int i = 0; i < 3000; i++) {
    last = join(i, i + 1);
    length = length + joinBoxes(new Int(i % 10), boxA).length();
}
print(last);
print(length);

// The type is string, also with a box in front.
function kind(string s): string { return "string"; }
function kind(Int n): string { return "Int"; }
print(kind($"{boxA}"));
print(kind($"{boxA}{boxB}"));
print(kind($"{a}{b}"));
