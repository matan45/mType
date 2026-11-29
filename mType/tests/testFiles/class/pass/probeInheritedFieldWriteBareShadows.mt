// MYT-565 probe 3w (LIMIT, tripwire, MYT-498): a bare WRITE to a field
// inherited from a GENERIC parent does not fail. It silently declares a new
// local variable, so the field keeps its old value. The bare read right after
// the write sees the local (99); `this.baseCount` still reads 3.
// Same root cause as the bare read (parent looked up as "CounterBase<T>").
// Design element: the MYT-573 rule "abstract bases declare no fields".
// Tripwire: flips to `99` / `99` when MYT-498 lands.

import * from "../../lib/primitives/Int.mt";

class CounterBase<T> {
    public int baseCount;
    public constructor() { this.baseCount = 3; }
}

class Counter<T> extends CounterBase<T> {
    public constructor() : super() {}
    public function bump(): void {
        baseCount = 99;
        print(baseCount);
    }
    public function read(): int { return this.baseCount; }
}

function main(): void {
    Counter<Int> c = new Counter<Int>();
    c.bump();
    print(c.read());
}

main();

// Expected output:
// 99
// 3
