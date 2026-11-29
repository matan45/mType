// MYT-594: a non-generic subclass binds the base's type parameter to a
// concrete type: IntColl extends AbstractColl<Int> implements Coll<Int>. The
// inherited get(int): E is seen as get(int): Int, which matches Coll<Int>.

import * from "../../lib/primitives/Int.mt";

interface Coll<T> {
    function size(): int;
    function get(int index): T;
}

abstract class AbstractColl<E> {
    private E[] data;
    private int n;
    public constructor() {
        this.data = new E[4];
        this.n = 0;
    }
    public function push(E item): void {
        this.data[this.n] = item;
        this.n = this.n + 1;
    }
    public function count(): int { return this.n; }
    public function get(int index): E { return this.data[index]; }
}

class IntColl extends AbstractColl<Int> implements Coll<Int> {
    public constructor() : super() {}
    public function size(): int { return this.count(); }
}

IntColl ic = new IntColl();
ic.push(new Int(5));
Coll<Int> c = ic;
print(c.size());
Int x = c.get(0);
print(x.getValue());

// Expected output:
// 1
// 5
