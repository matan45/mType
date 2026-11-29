// MYT-565 probe 4 TARGET (registered skipped): the desired behaviour for an
// interface with two same-name methods of different arity, implemented by a
// class and called through the interface-typed receiver. Today the class fails
// the implements-check with "Method 'put' in class 'SumAcc' has 1 parameters
// but interface 'Acc<Int>' requires 2 parameters" (pinned by
// interface/error/probeInterfaceArityOverload.mt). Un-skip when MYT-581 lands
// (MYT-581 AC7: "Probe 4 of MYT-565 becomes a passing fixture").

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
    public function getTotal(): int { return this.total; }
}

SumAcc s = new SumAcc();
Acc<Int> a = s;
a.put(new Int(1));
a.put(new Int(2), new Int(3));
print(s.getTotal());

// Expected output:
// 6
