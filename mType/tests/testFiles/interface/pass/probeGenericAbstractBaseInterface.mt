// MYT-565 probe 1: a generic abstract base class carries `implements Coll<T>`;
// the concrete generic subclass only `extends` it. An instance is assigned to
// an interface-typed variable and every interface method is called through it.
// Design element: abstract collection bases (MYT-573). The base declares no
// fields, matching the MYT-573 rule.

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

class ArrayColl<T> extends AbstractColl<T> {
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

ArrayColl<Int> a = new ArrayColl<Int>();
Coll<Int> c = a;
print(c.isBlank());
a.push(new Int(10));
a.push(new Int(20));
print(c.size());
print(c.isBlank());
Int second = c.get(1);
print(second.getValue());

// Expected output:
// true
// 2
// false
// 20
