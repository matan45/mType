// MYT-565 probe 4 (tripwire): an interface declares two same-name methods of
// different arity and a class implements both. The interface declaration is
// accepted (no duplicate-name check), but the implements-check fetches the
// class method by name only (`getMethod(name)` returns the first overload), so
// the 2-arity signature is compared against the 1-arity method.
// Design element: Java-shaped overloads such as sorted()/sorted(Comparator)
// (MYT-581).
// Tripwire: flips when MYT-581 lands; then un-skip
// interface/pass/probeInterfaceArityOverloadTarget.mt (MYT-581 AC7).

import * from "../../lib/primitives/Int.mt";

interface Acc<T> {
    function put(T a): void;
    function put(T a, T b): void;
}

class SumAcc implements Acc<Int> {
    private int total;
    public constructor() { this.total = 0; }
    public function put(Int a): void { this.total = this.total + a.getValue(); }
    public function put(Int a, Int b): void { this.total = this.total + a.getValue() + b.getValue(); }
}

print("unreachable");

// Expected error: Method 'put' in class 'SumAcc' has 1 parameters but interface
