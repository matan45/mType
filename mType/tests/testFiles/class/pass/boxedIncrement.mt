// ++, -- and - work on an Int and a Float as on the number inside. They used to
// compile and to fail when they ran. x++ gives the object as it was before.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";

class Counter {
    public Int hits = 4;
    public static Int all = 10;
    public Float weight;
    public constructor() { this.weight = new Float(1.5); }
    public function hit(): Int { return this.hits++; }
    public function bare(): Int { hits--; return hits; }
}

interface Step { function run(): Int; }

function bump(Int value): Int {
    value++;
    return value;
}

// A lambda counts the variable of the function up, not a copy.
function captured(): string {
    Int held = 1;
    Step step = () -> held++;
    Step back = () -> { --held; return held; };
    return step.run() + " " + step.run() + " " + held + " " + back.run() + " " + held;
}

Int a = 5;
a++;
++a;
print("statement " + a);
Int before = a++;
Int after = ++a;
int plain = a--;
print("value " + before + " " + after + " " + plain + " " + a);
Int same = a;
a++;
print("same " + same + " " + a);

Counter c = new Counter();
Int hit = c.hit();
c.weight++;
c.weight--;
++c.weight;
Counter::all--;
print("fields " + hit + " " + c.hits + " " + c.bare() + " " + c.weight + " " + Counter::all);

Int[] row = [1, 2];
row[0]++;
Int old = row[1]--;
print("elements " + row[0] + " " + row[1] + " " + old);

print("argument " + bump(3) + " " + bump(new Int(4)));
print("captured " + captured());

Float f = 2.5;
int negative = -a;
Int kept = -a;
float half = -f;
print("minus " + negative + " " + kept + " " + half + " " + (-a + 1) + " " + (-c.hits));

Int loop = 0;
int sum = 0;
while (loop < 100) {
    sum += loop++;
}
print("loop " + loop + " " + sum);

// Expected output:
// statement 7
// value 7 9 9 8
// same 8 9
// fields 4 5 4 2.5 9
// elements 2 1 2
// argument 4 5
// captured 1 2 3 2 2
// minus -9 -9 -2.5 -8 -4
// loop 100 4950
