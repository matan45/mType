// MYT-594: a method inherited from a base class satisfies the interface, even
// when the base names its type parameter differently. AbstractColl<E> declares
// get(int): E. ArrayColl<T> extends AbstractColl<T>, so seen from ArrayColl the
// inherited method is get(int): T, which matches Coll<T>. Before MYT-594 this
// failed with "must implement method 'get'".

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

class ArrayColl<T> extends AbstractColl<T> implements Coll<T> {
    public constructor() : super() {}
    public function size(): int { return this.count(); }
}

ArrayColl<Int> a = new ArrayColl<Int>();
a.push(new Int(10));
a.push(new Int(20));
Coll<Int> c = a;
print(c.size());
Int second = c.get(1);
print(second.getValue());

// Expected output:
// 2
// 20
