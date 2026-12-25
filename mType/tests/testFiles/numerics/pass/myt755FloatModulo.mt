// MYT-755: `%` on floats is the remainder with the sign of the left operand, as
// in Java. It used to compile and to fail when it ran.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";

function rest(float a, float b): float { return a % b; }

class Meter {
    public float level = 7.5;
    public constructor() {}
}

float sum = 0.0;
for (int i = 0; i < 20000; i++) { sum += rest(i + 0.5, 3.0); }
print(sum);
print(rest(-5.5, 2.0));
print(rest(5.5, -2.0));
print(7 % 2.5);
print(7.5 % 2);
print(new Float(7.5) % new Int(2));
print(new Float(7.5) % 2.0);
print(new Float(7.5) % new Float(2.0));
print(new Float(7.5).modulo(new Float(2.0)));
float x = 9.5;
x %= 4.0;
print(x);
x %= 1;
print(x);
Meter meter = new Meter();
meter.level %= 2.0;
float[] levels = [5.5, 9.0];
levels[1] %= 2.5;
print(meter.level + " " + levels[1]);
print(5.5 % 2.0);
print(-5.5 % 2.0 + 1);
