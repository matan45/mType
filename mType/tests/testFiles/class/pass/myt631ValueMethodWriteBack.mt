// MYT-631 (MYT-613 item 2): a method of a value class that assigns a field of
// `this` changes the variable it is called on (C#'s rule for a struct), as
// `p.x = v` does (MYT-612). The call ran on a copy that was dropped, so
// `c.bump()` changed nothing the caller could see, in either tier.
// A call on something that is not stored anywhere (a call result, `new`),
// on a parameter or on a for-each variable changes that copy only.
value class Counter {
    public int n;
    public constructor(int n) { this.n = n; }
    public function bump(): void { this.n = this.n + 1; }
    public function next(): int { this.n = this.n + 1; return this.n; }
    public function add(int d): Counter { this.n = this.n + d; return this; }
    public function bumpTwice(): void { this.bump(); bump(); }
    public function get(): int { return this.n; }
}

value class Pair {
    public Counter a;
    public Counter b;
    public constructor() { this.a = new Counter(1); this.b = new Counter(2); }
    public function bumpA(): void { this.a.bump(); }
    public function bumpB(): void { b.bump(); }
    public function sum(): int { return this.a.get() + this.b.get(); }
}

value class Cell<T> {
    public T item;
    public int writes;
    public constructor(T item) { this.item = item; this.writes = 0; }
    public function set(T next): void { this.item = next; this.writes = this.writes + 1; }
    public function get(): T { return this.item; }
}

value class Clamp {
    public float w;
    public int hits;
    public constructor(float w) { this.w = w; this.hits = 0; }
    // A local named like a field: the method does not change `this`, so a
    // final variable may call it.
    public function clamped(): float {
        float w = this.w;
        if (w > 1.0) { w = 1.0; }
        return w;
    }
    // The local ends with its block: the stores after it are the fields'.
    public function reset(): void {
        if (this.hits >= 0) { int hits = 5; hits = hits + 1; }
        hits = 0;
        w = 0.5;
    }
    public function touch(): void { this.hits = this.hits + 1; }
}

class Holder {
    public Counter c;
    public Counter[] slots;
    public static Counter total = new Counter(0);
    public constructor() {
        this.c = new Counter(100);
        this.slots = new Counter[2];
        this.slots[0] = new Counter(5);
        this.slots[1] = new Counter(6);
    }
    public function touch(): void { this.c.bump(); c.bump(); }
    public static function hit(): void { total.bump(); Holder::total.bump(); }
    public function hitFromInstance(): void { total.bump(); }
}

interface Action { function run(): void; }
interface Reader { function read(): int; }

function make(): Counter { return new Counter(9); }

function locals(): int {
    Counter c = new Counter(1);
    c.bump();
    int r = c.next();
    c.bumpTwice();
    return c.get() * 100 + r;
}

function byParameter(Counter c): int {
    c.bump();
    c.bump();
    return c.get();
}

function nestedArguments(): int {
    Counter a = new Counter(0);
    Counter b = new Counter(10);
    a.add(b.next());
    a.add(b.next()).bump();
    return a.get() * 1000 + b.get();
}

function throughLambda(): int {
    Counter c = new Counter(0);
    Action inc = () -> { c.bump(); };
    inc.run();
    inc.run();
    c.bump();
    return c.get();
}

function changedAfterCapture(): int {
    Counter c = new Counter(0);
    Reader read = () -> c.get();
    c.bump();
    return read.read();
}

Counter global = new Counter(10);
global.bump();
print("global: " + global.get());
print("expression: " + global.next() + " " + global.next() + " -> " + global.get());
print("locals: " + locals());

Counter source = new Counter(7);
print("parameter: " + byParameter(source) + ", caller keeps " + source.get());
print("nested arguments: " + nestedArguments());

Holder h = new Holder();
h.c.bump();
h.touch();
print("field: " + h.c.get());
Holder::hit();
Holder::total.bump();
h.hitFromInstance();
print("static: " + Holder::total.get());

Pair p = new Pair();
p.a.bump();
p.bumpA();
p.bumpB();
print("nested value: " + p.a.get() + " " + p.b.get() + " sum " + p.sum());

Counter[] xs = new Counter[3];
for (int i = 0; i < 3; i++) { xs[i] = new Counter(i * 10); }
xs[1].bump();
xs[2].bumpTwice();
int taken = xs[0].next();
print("array: " + xs[0].get() + " " + xs[1].get() + " " + xs[2].get() + " taken " + taken);
h.slots[1].bump();
print("field array: " + h.slots[0].get() + " " + h.slots[1].get());
Pair[] pairs = new Pair[2];
pairs[0] = new Pair();
pairs[1] = new Pair();
pairs[1].a.bump();
print("array chain: " + pairs[0].a.get() + " " + pairs[1].a.get());

for (Counter each : xs) { each.bump(); }
print("for-each copy: " + xs[0].get() + " " + xs[1].get() + " " + xs[2].get());

make().bump();
print("temporary: " + make().get());

Counter? maybe = new Counter(3);
maybe?.bump();
Counter? none = null;
none?.bump();
print("safe call: " + maybe?.get() + " " + (none == null));

Cell<Counter> cell = new Cell<Counter>(new Counter(1));
cell.set(new Counter(2));
cell.set(new Counter(3));
cell.item.bump();
print("generic: " + cell.get().get() + " writes " + cell.writes);

print("lambda: " + throughLambda() + " " + changedAfterCapture());

Counter copy = global;
copy.bump();
print("copies: " + global.get() + " " + copy.get());

final Clamp fixed = new Clamp(3.0);
Clamp k = new Clamp(3.0);
k.touch();
k.touch();
int touched = k.hits;
k.reset();
print("shadowing: " + fixed.clamped() + " " + fixed.w + " " + touched + " " + k.hits + " " + k.w);

// Expected output:
// global: 11
// expression: 12 13 -> 13
// locals: 503
// parameter: 9, caller keeps 7
// nested arguments: 23012
// field: 103
// static: 4
// nested value: 3 3 sum 6
// array: 1 11 22 taken 1
// field array: 5 7
// array chain: 1 2
// for-each copy: 1 11 22
// temporary: 9
// safe call: 4 true
// generic: 4 writes 2
// lambda: 3 1
// copies: 13 14
// shadowing: 1 3 2 0 0.5
