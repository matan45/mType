// MYT-625: function JIT compiles THROW. A hot method that throws on its cold
// path is compiled (it used to bail out of the JIT entirely), and its
// exception reaches the right catch with the same type, message and order in
// both tiers: caught in a loop, through an intermediate function, as a
// superclass, thrown from inside a compiled loop, and rethrown after a catch.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class Box {
    public int[] data;
    public int n;
    constructor() { this.data = [10, 20, 30, 40]; this.n = 4; }
    public function get(int i): int {
        if (i < 0 || i >= this.n) {
            throw new IndexOutOfBoundsException("index out of range");
        }
        return this.data[i];
    }
}

function viaFunction(Box b, int i): int {
    return b.get(i) + 1;
}

// Throws from inside its own loop; the caller catches.
function sumUntil(int[] xs, int bad): int {
    int s = 0;
    for (int i = 0; i < xs.length; i++) {
        if (xs[i] == bad) {
            throw new IllegalStateException("found " + bad);
        }
        s = s + xs[i];
    }
    return s;
}

// Catches, then throws a new exception from the handler.
function translate(Box b, int i): int {
    try {
        return b.get(i);
    } catch (IndexOutOfBoundsException e) {
        throw new IllegalStateException("translated: " + e.getMessage());
    }
}

Box b = new Box();
int sum = 0;
for (int r = 0; r < 20000; r++) {
    sum = sum + b.get(r % 4);
}
print("hot sum " + sum);

int caught = 0;
for (int r = 0; r < 3000; r++) {
    try {
        sum = sum + b.get(r % 5);
    } catch (IndexOutOfBoundsException e) {
        caught = caught + 1;
    }
}
print("caught " + caught + ", sum " + sum);

for (int r = 0; r < 5000; r++) {
    sum = sum + viaFunction(b, r % 4);
}
try {
    viaFunction(b, 7);
} catch (IndexOutOfBoundsException e) {
    print("through a function: " + e.getMessage());
}
try {
    b.get(-1);
} catch (Exception e) {
    print("as Exception: " + e.getMessage());
}

int[] xs = [1, 2, 3, 4, 5, 6, 7, 8];
int total = 0;
int found = 0;
for (int r = 0; r < 4000; r++) {
    try {
        total = total + sumUntil(xs, (r % 10) + 1);
    } catch (IllegalStateException e) {
        found = found + 1;
    }
}
print("loop throws " + found + ", total " + total);

int translated = 0;
for (int r = 0; r < 3000; r++) {
    try {
        translate(b, r % 6);
    } catch (IllegalStateException e) {
        translated = translated + 1;
    }
}
print("translated " + translated);
print("sum " + sum);

// Expected output:
// hot sum 500000
// caught 600, sum 560000
// through a function: index out of range
// as Exception: index out of range
// loop throws 3200, total 28800
// translated 1000
// sum 690000
