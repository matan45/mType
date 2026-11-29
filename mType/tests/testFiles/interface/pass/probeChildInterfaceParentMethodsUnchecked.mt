// MYT-565 probe 2c (LIMIT, tripwire): a class implementing a child interface
// (Lst<T> extends Coll<T>) compiles WITHOUT implementing the parent
// interface's methods. The implements-check (InterfaceRegistrar.cpp) iterates
// only the child interface's own signatures, so a missing `size()` surfaces
// only at run time, when it is called. This explains why probe 2b compiles.
// `size()` is deliberately never called here.
// Tripwire (MYT-595): flips (compile error "must implement method 'size'") when the
// implements-check walks parent interfaces.

import * from "../../lib/primitives/Int.mt";

interface Coll<T> {
    function size(): int;
}

interface Lst<T> extends Coll<T> {
    function get(int index): T;
}

class HalfLst<T> implements Lst<T> {
    private T item;
    public constructor(T item) { this.item = item; }
    public function get(int index): T { return this.item; }
}

Lst<Int> l = new HalfLst<Int>(new Int(4));
Int v = l.get(0);
print(v.getValue());
print(l isClassOf Coll);
print("compiled without size()");

// Expected output:
// 4
// true
// compiled without size()
