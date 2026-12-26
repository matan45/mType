// MYT-754: a compiled loop is given the variables that it names. The others of
// the script keep their values: those of every kind, those that only a lambda
// or a handler reads, and those of an outer loop.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

value class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
}

class Counter {
    public int count = 0;
    public function add(int n): int { this.count = this.count + n; return this.count; }
}

interface Reader { function read(): int; }

function mixed(int a, int b): int { int c = a * 3; int d = c - b; int e = d + a; return e % 11; }

function half(int n): int { if (n == 1700) { throw new Exception("at " + n); } return n / 2; }

function firstOver(int limit): string {
    string unused = "kept";
    float factor = 1.5;
    int sum = 0;
    for (int i = 0; i < 5000; i++) {
        sum = sum + i % 7;
        if (sum > limit) { return unused + " " + factor + " " + i; }
    }
    return unused + " none " + factor;
}

int before = 41;
string name = "name";
float ratio = 0.25;
bool flag = true;
Counter counter = new Counter();
Counter idle = new Counter();
Point moved = new Point(1, 2);
Point still = new Point(3, 4);
int[] numbers = [5, 6, 7];
String? nothing = null;
ArrayList<Int> list = new ArrayList<Int>();
for (int i = 0; i < 40; i++) { list.add(new Int(i)); }
int onlyInLoop = 0;
int total = 0;

// Ints only.
for (int i = 0; i < 3000; i++) { total = total + i % 5; onlyInLoop = i; }
print(total + " " + onlyInLoop + " " + before + " " + name + " " + ratio + " " + flag);

// Objects, with calls and fields.
for (int i = 0; i < 3000; i++) { total = total + counter.add(1) % 3; total = total + counter.count % 2; }
print(total + " " + counter.count + " " + idle.count + " " + numbers[2] + " " + (nothing == null));

// A callee with variables of its own, inlined.
for (int i = 0; i < 3000; i++) { total = total + mixed(i, before); }
print(total + " " + before);

// A value object that the loop changes, and one that it does not name.
for (int i = 0; i < 3000; i++) { moved.x = moved.x + i % 2; }
print(moved.x + " " + moved.y + " " + still.x + " " + still.y);

// Lambdas: one made before the loop, one in it.
int seen = 7;
Reader reader = () -> seen;
int captured = 9;
for (int i = 0; i < 3000; i++) {
    Reader inner = () -> captured;
    total = total + inner.read() + reader.read();
}
seen = 8;
print(total + " " + reader.read() + " " + captured);

// A loop in a loop.
int outer = 0;
string tag = "t";
while (outer < 60) {
    int start = outer * 2;
    string label = tag + outer;
    for (int i = 0; i < 100; i++) { total = total + i % 3; }
    total = total + start + label.length();
    outer++;
}
print(total + " " + outer + " " + tag);

// A loop left by an exception.
int reached = 0;
string note = "note";
try {
    for (int i = 0; i < 3000; i++) { reached = i; total = total + half(i); }
} catch (Exception e) {
    print(e.getMessage() + " " + reached + " " + note + " " + total);
}

// For-each.
int rounds = 0;
while (rounds < 100) { for (Int n : list) { total = total + n.getValue(); } rounds++; }
print(total + " " + list.size() + " " + ratio);

print(firstOver(6000));
print(firstOver(100000));
