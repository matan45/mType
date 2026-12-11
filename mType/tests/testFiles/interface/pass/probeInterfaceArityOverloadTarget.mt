// MYT-565 probe 4 TARGET (passing since MYT-581): an interface with two
// same-name methods of different arity, implemented by a class and called
// through the interface-typed receiver. Before MYT-581 the class failed the
// implements-check with "Method 'put' in class 'SumAcc' has 1 parameters but
// interface 'Acc<Int>' requires 2 parameters" (MYT-581 AC7).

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
