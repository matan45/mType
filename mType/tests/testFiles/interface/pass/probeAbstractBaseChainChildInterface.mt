// MYT-565 probe 2b: MYT-573's real shape. A second abstract base extends the
// first AND implements a child interface (Lst<T> extends Coll<T>); the
// concrete class only extends the second base. Methods of the parent
// interface (Coll) come from the first base.
// Design element: `AbstractList<T> extends AbstractCollection<T> implements
// List<T>` (MYT-573).
// Note: this compiles because the implements-check only walks the child
// interface's OWN signatures; see probeChildInterfaceParentMethodsUnchecked.
// (MYT-595; fixing it also needs MYT-594 or this shape stops compiling.)

import * from "../../lib/primitives/Int.mt";

interface Coll<T> {
    function size(): int;
    function isBlank(): bool;
}

interface Lst<T> extends Coll<T> {
    function get(int index): T;
}

abstract class AbstractColl<T> implements Coll<T> {
    public constructor() {}
    public abstract function size(): int;
    public function isBlank(): bool {
        return this.size() == 0;
    }
}

abstract class AbstractLst<T> extends AbstractColl<T> implements Lst<T> {
    public constructor() : super() {}
    public abstract function get(int index): T;
}

class ArrLst<T> extends AbstractLst<T> {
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

ArrLst<Int> a = new ArrLst<Int>();
a.push(new Int(7));
Lst<Int> l = a;
print(l.size());
print(l.isBlank());
Int v = l.get(0);
print(v.getValue());
Coll<Int> c = l;
print(c.size());

// Expected output:
// 1
// false
// 7
// 1
