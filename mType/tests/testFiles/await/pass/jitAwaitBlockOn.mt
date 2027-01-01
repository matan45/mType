// MYT-694, MYT-699: blockOn in compiled code while compiled calls wait. Each
// part runs without a wait first, until its functions are compiled.

import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/primitives/Int.mt";

class Log {
    public static string text = "";

    public static function add(string entry): void {
        Log::text = Log::text + entry + " ";
    }

    public static function show(string title): void {
        print(title + ": " + Log::text);
        Log::text = "";
    }
}

class Point {
    public int x;
    public int y;

    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }

    public function sum(): int {
        return this.x + this.y;
    }
}

function async step(int i, bool waits): Promise<Int> {
    Point p = new Point(i, 1);
    if (waits) {
        Log::add("w" + i);
        await delay(0);
        Log::add("g" + i);
    }
    if (i < 0) {
        throw new RuntimeException("step " + i);
    }
    return new Int(p.sum());
}

function async twice(int i, bool waits): Promise<Int> {
    int first = i * 10 + (await step(i, waits)).getValue();
    return new Int(first + (await step(i + 1, waits)).getValue());
}

// Not async: the objects and operands of its own call stay where they are.
function block(int i, bool waits): int {
    Point p = new Point(i, 2);
    int got = p.sum() * 1000 + blockOn(twice(i, waits)).getValue();
    return got + p.sum();
}

// Waits with blockOn first, then it is put aside.
function async both(int i, bool waits): Promise<Int> {
    Point p = new Point(i, 3);
    int a = blockOn(step(i, waits)).getValue();
    int b = (await step(i + 1, waits)).getValue();
    return new Int(a * 100 + b + p.sum());
}

// What blockOn runs calls blockOn itself, and compiled calls that wait.
function async nested(int i, bool waits): Promise<Int> {
    if (waits) {
        await delay(0);
    }
    Promise<Int> beside = twice(i + 20, waits);
    int inner = block(i, waits);
    return new Int(inner + (await beside).getValue());
}

function guarded(int i, bool waits): int {
    Point p = new Point(i, 4);
    try {
        return blockOn(step(i, waits)).getValue() + p.sum();
    } catch (RuntimeException e) {
        if (waits) {
            Log::add("caught " + e.getMessage());
        }
        return p.sum();
    }
}

function loop(int n, int every): int {
    Point p = new Point(0, 5);
    int total = 0;
    for (int i = 1; i <= n; i++) {
        total = total + i * blockOn(step(i, i % every == 0)).getValue();
        p.x = p.x + 1;
    }
    return total + p.sum();
}

// Its loop is hot when it waits, and runs below the hot loop of `loops`.
function async spins(int n, bool waits): Promise<Int> {
    if (waits) {
        await delay(0);
    }
    int sum = 0;
    for (int j = 0; j < n; j++) {
        sum = sum + (await step(j, waits && j == n - 10)).getValue();
    }
    return new Int(sum);
}

function loops(int n): int {
    Point p = new Point(0, 6);
    int total = 0;
    for (int i = 1; i <= n; i++) {
        total = total + i * blockOn(spins(60, i % 20 == 0)).getValue();
        p.x = p.x + 1;
    }
    return total + p.sum();
}

int warm = 0;
for (int i = 0; i < 200; i++) {
    warm = warm + block(i, false) + blockOn(both(i, false)).getValue();
    warm = warm + blockOn(nested(i, false)).getValue() + guarded(i % 2 == 0 ? i : -i, false);
}
print("warm " + warm);

// A compiled call waits already when another one blocks.
Promise<Int> other = twice(7, true);
print(block(3, true));
Log::show("beside");
print((await other).getValue());
Log::show("after");

print((await both(4, true)).getValue());
Log::show("both");

print(blockOn(nested(2, true)).getValue());
Log::show("nested");

Promise<Int> waiting = step(50, true);
print(guarded(-6, true) + " " + guarded(6, true));
print((await waiting).getValue());
Log::show("guarded");

// In a hot loop; a compiled call waits since before it began.
Promise<Int> since = twice(90, true);
print(loop(300, 100));
print((await since).getValue());
Log::show("loop");

print(loops(60));
Log::show("loops");
