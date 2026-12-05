// MYT-624: what stays legal now that a nullable value cannot be assigned to a
// slot declared without `?`: a value narrowed by a null check, a nullable
// target, a slot typed by an unbound type parameter (which may be instantiated
// nullable, MYT-280), and a type-inferred local (it takes the value's
// nullability).

import * from "../../lib/primitives/Int.mt";

function maybe(bool some): Int? {
    if (some) { return new Int(7); }
    return null;
}

class Holder {
    public Int? opt;
    public Int must;
    public constructor() { this.opt = null; this.must = new Int(0); }
    public function get(): Int? { return this.opt; }
}

class Slot<T> {
    private T item;
    public constructor(T item) { this.item = item; }
    public function swap(T? other): T {
        T keep = this.item;
        this.item = other;
        return keep;
    }
    public function isEmpty(): bool { return this.item == null; }
}

function narrowedByGuard(Int? a): int {
    if (a == null) { return -1; }
    Int b = a;
    return b.getValue();
}

function inferredLocal(): bool {
    x = maybe(true);
    x = maybe(false);
    return x == null;
}

Int? a = maybe(true);
if (a != null) {
    Int b = a;
    print("narrowed: " + b.getValue());
}
print("guard: " + narrowedByGuard(maybe(true)) + " " + narrowedByGuard(maybe(false)));

Int? c = a;
c = maybe(false);
print("nullable target: " + (c == null));

Holder h = new Holder();
h.opt = maybe(true);
Int? fromMethod = h.get();
if (fromMethod != null) {
    h.must = fromMethod;
}
print("field: " + h.must.getValue());

Slot<Int> slot = new Slot<Int>(new Int(3));
Int? previous = slot.swap(null);
print("type parameter slot: " + slot.isEmpty() + " " + (previous == null));

print("inferred local: " + inferredLocal());

// Expected output:
// narrowed: 7
// guard: 7 -1
// nullable target: true
// field: 7
// type parameter slot: true false
// inferred local: true
