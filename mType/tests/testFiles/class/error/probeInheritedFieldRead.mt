// MYT-565 probe 3 (tripwire, MYT-498): a subclass reads a field inherited from
// a GENERIC parent by bare name. The compiler looks the parent up by its full
// declared name ("CounterBase<T>"), finds nothing, and never walks the chain,
// so the bare read fails. Reading it as `this.baseCount` works (already
// covered by class/pass/genericInheritance.mt).
// Design element: the MYT-573 rule "abstract bases declare no fields".
// Wrapped in main() so no global variable can satisfy the bare name.
// Tripwire: flips when MYT-498 lands.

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

// Expected error: Variable 'baseCount' is not defined
