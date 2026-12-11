// MYT-631: the write-back of a value-class method call, in code hot enough
// for the function JIT, an OSR loop and the inliner. Both tiers print the
// same numbers; the receiver used to keep its old value in both.
value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): void { this.n = this.n + 1; }
    public function next(): int { this.n = this.n + 1; return this.n; }
    public function label(): string { this.n = this.n + 1; return "n" + this.n; }
    public function get(): int { return this.n; }
}

value class Vec {
    public float x;
    public float y;
    public constructor(float x, float y) { this.x = x; this.y = y; }
    public function move(float dx, float dy): void { this.x = this.x + dx; this.y = this.y + dy; }
    public function scale(float f): Vec { this.x = this.x * f; this.y = this.y * f; return this; }
}

class Body {
    public Vec position;
    public Counter steps;
    public constructor() { this.position = new Vec(0.0, 0.0); this.steps = new Counter(0); }
    public function step(): void { this.position.move(1.0, 0.5); steps.bump(); }
}

function hotLocal(int rounds): int {
    Counter c = new Counter(0);
    int sum = 0;
    for (int i = 0; i < rounds; i++) {
        c.bump();
        sum = sum + c.next();
    }
    return sum + c.get();
}

function hotField(int rounds): float {
    Body body = new Body();
    for (int i = 0; i < rounds; i++) {
        body.step();
        body.position.move(0.0, 0.5);
    }
    return body.position.x + body.position.y + body.steps.get();
}

// The compiler's temporaries (the call's result; array, index and element of
// an element receiver) share slots: one slot holds an array, an int and a
// string in turn within one compiled loop.
function hotMixed(int rounds): int {
    Counter[] cells = new Counter[2];
    cells[0] = new Counter(0);
    cells[1] = new Counter(0);
    Counter c = new Counter(0);
    int sum = 0;
    string last = "";
    for (int i = 0; i < rounds; i++) {
        cells[i % 2].bump();
        sum = sum + c.next();
        sum = sum + cells[i % 2].next();
        last = c.label();
    }
    if (last != "n80") { return -1; }
    return sum + cells[0].get() * 3 + cells[1].get() * 7 + c.get();
}

int total = 0;
for (int k = 0; k < 300; k++) { total = total + hotLocal(40); }
print("function: " + total);
print("field: " + hotField(5000));

Counter top = new Counter(0);
int acc = 0;
for (int i = 0; i < 20000; i++) {
    top.bump();
    acc = acc + top.next() % 7;
}
print("script loop: " + top.get() + " " + acc);

Counter[] row = new Counter[4];
for (int i = 0; i < 4; i++) { row[i] = new Counter(0); }
for (int i = 0; i < 20000; i++) { row[i % 4].bump(); }
print("array: " + row[0].get() + " " + row[1].get() + " " + row[2].get() + " " + row[3].get());

int mixed = 0;
for (int k = 0; k < 300; k++) { mixed = mixed + hotMixed(40); }
print("mixed function: " + mixed);

Counter[] cells = new Counter[2];
cells[0] = new Counter(0);
cells[1] = new Counter(0);
Counter d = new Counter(0);
int mixedAcc = 0;
string tag = "";
for (int i = 0; i < 20000; i++) {
    cells[i % 2].bump();
    mixedAcc = mixedAcc + d.next() % 5;
    mixedAcc = mixedAcc + cells[i % 2].next() % 3;
    tag = d.label();
}
print("mixed script loop: " + mixedAcc + " " + cells[0].get() + " " + cells[1].get() + " " + d.get() + " " + tag);

Vec v = new Vec(1.0, 2.0);
for (int i = 0; i < 3000; i++) { v.move(0.5, 0.25); }
Vec doubled = v.scale(2.0);
print("vector: " + v.x + " " + v.y + " " + doubled.x);

// Expected output:
// function: 516000
// field: 15000
// script loop: 40000 59999
// array: 5000 5000 5000 5000
// mixed function: 876000
// mixed script loop: 60002 20000 20000 40000 n40000
// vector: 3002 1504 3002
