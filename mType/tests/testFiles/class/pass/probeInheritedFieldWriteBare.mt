// MYT-565 probe 3w (tripwire flipped by MYT-498): a bare WRITE to a field
// inherited from a GENERIC parent stores the field. It used to declare a new
// local variable silently, so the field kept its old value (the probe printed
// 99 / 3). Same root cause as the bare read (parent looked up as
// "CounterBase<T>").
// Design element: the MYT-573 rule "abstract bases declare no fields".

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
// 99
