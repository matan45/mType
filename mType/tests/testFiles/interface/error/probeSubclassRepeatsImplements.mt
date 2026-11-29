// MYT-565 probe 2 (tripwire): as probe 1, but the concrete subclass repeats
// `implements Coll<T>` while inheriting `isBlank` from the abstract base.
// Design element: whether the six collections can keep their `implements`
// clause once they extend a base (MYT-573).
//
// Today the implements-check looks only at the class's OWN methods
// (InterfaceRegistrar.cpp getMethod, no parent walk; validation runs before
// parent linking), so the inherited `isBlank` is not seen.
// Tripwire (MYT-594): flips when the implements-check honours inherited methods; then
// un-skip interface/pass/probeSubclassRepeatsImplementsTarget.mt.

import * from "../../lib/primitives/Int.mt";

interface Coll<T> {
    function size(): int;
    function get(int index): T;
    function isBlank(): bool;
}

abstract class AbstractColl<T> implements Coll<T> {
    public constructor() {}
    public abstract function size(): int;
    public abstract function get(int index): T;
    public function isBlank(): bool {
        return this.size() == 0;
    }
}

class ArrayColl<T> extends AbstractColl<T> implements Coll<T> {
    private T[] data;
    private int n;
    public constructor() : super() {
        this.data = new T[4];
        this.n = 0;
    }
    public function push(T item): void {
        this.data[this.n] = item;
        this.n = this.n + 1;
    }
    public function size(): int { return this.n; }
    public function get(int index): T { return this.data[index]; }
}

print("unreachable");

// Expected error: Class 'ArrayColl' must implement method 'isBlank'
