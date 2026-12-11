// MYT-565 probe 1b: the abstract base uses a different type-parameter letter
// than one of its subclasses. Assignment to Coll<Int>, calls and the runtime
// parameterized `isClassOf Coll<Int>` work for both. The tripwire (line 2)
// flipped to `true` in MYT-610: inherited interface arguments are now
// substituted through the extends chain (RuntimeSubtypeChecker); the
// inherited `Coll<E>` used to be substituted with the object's own bindings,
// so only a subclass reusing the base's letter matched.

import * from "../../lib/primitives/Int.mt";

interface Coll<T> {
    function size(): int;
}

abstract class AbstractColl<E> implements Coll<E> {
    public constructor() {}
    public abstract function size(): int;
}

class SameLetter<E> extends AbstractColl<E> {
    public constructor() : super() {}
    public function size(): int { return 1; }
}

class OtherLetter<T> extends AbstractColl<T> {
    public constructor() : super() {}
    public function size(): int { return 2; }
}

SameLetter<Int> s = new SameLetter<Int>();
OtherLetter<Int> o = new OtherLetter<Int>();
print(s isClassOf Coll<Int>);
print(o isClassOf Coll<Int>);
print(o isClassOf Coll);
Coll<Int> c = o;
print(c.size());

// Expected output:
// true
// true
// true
// 2
