// MYT-565 probe 2c (fixed by MYT-595): a class implementing a child interface
// (Lst<T> extends Coll<T>) must also implement the PARENT interface's methods.
// Before MYT-595 the implements-check iterated only the child interface's own
// signatures, so this compiled and the missing `size()` surfaced only at run
// time, when it was called. The check now walks the whole `extends` closure,
// with generic arguments substituted, and names the interface the class reached
// the missing method through.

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
print("unreachable");

// Expected error: Class 'HalfLst' must implement method 'size' from interface 'Coll<T>' (via 'Lst<T>')
