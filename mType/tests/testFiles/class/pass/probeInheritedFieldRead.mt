// MYT-565 probe 3 (tripwire flipped by MYT-498): a subclass reads a field
// inherited from a GENERIC parent by bare name. The compiler looked the parent
// up by its full declared name ("CounterBase<T>"), found nothing, and never
// walked the chain, so the bare read failed with "Variable 'baseCount' is not
// defined". It now finds CounterBase. Reading it as `this.baseCount` always
// worked (class/pass/genericInheritance.mt).
// Design element: the MYT-573 rule "abstract bases declare no fields".
// Wrapped in main() so no global variable can satisfy the bare name.

import * from "../../lib/primitives/Int.mt";

class CounterBase<T> {
    public int baseCount;
    public constructor() { this.baseCount = 3; }
}

class Counter<T> extends CounterBase<T> {
    public constructor() : super() {}
    public function report(): void {
        print(baseCount);
    }
}

function main(): void {
    Counter<Int> c = new Counter<Int>();
    c.report();
}

main();

// Expected output:
// 3
