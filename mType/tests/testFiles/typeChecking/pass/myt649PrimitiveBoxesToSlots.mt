// MYT-649: Int, Float and Bool boxes go into int, float and bool fields,
// array elements and method parameters as their primitive values.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";

class Slots {
    public int count;
    public float ratio;
    public bool flag;
    public constructor() { this.count = 0; this.ratio = 0.0; this.flag = false; }
    public function twice(int n): int { return n * 2; }
    public function half(float f): float { return f / 2.0; }
    public function negate(bool b): bool { return !b; }
}

Int four = 4;
Float threeHalves = 1.5;
Bool yes = true;

Slots s = new Slots();
s.count = four;
s.ratio = threeHalves;
s.flag = yes;
print("fields " + (s.count + 1) + " " + (s.ratio * 2.0) + " " + s.flag);

int[] ints = [0];
float[] floats = [0.0];
bool[] bools = [false];
ints[0] = four;
floats[0] = threeHalves;
bools[0] = yes;
print("elements " + (ints[0] + 1) + " " + (floats[0] * 2.0) + " " + bools[0]);

print("methods " + s.twice(four) + " " + s.half(threeHalves) + " " + s.negate(yes));

// Hot loop: the JIT (and OSR) run the same unboxing stores and calls.
int total = 0;
for (int i = 0; i < 3000; i++) {
    s.count = four;
    ints[0] = four;
    total = total + s.count + ints[0] + s.twice(four);
}
print("hot " + total);

// Expected output:
// fields 5 3 true
// elements 5 3 true
// methods 8 0.75 false
// hot 48000
