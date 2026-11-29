// MYT-565 probe 1b (WORKS WITH LIMITS): the abstract base uses a different
// type-parameter letter than one of its subclasses. Assignment to Coll<Int>
// and calls work for both, but the runtime parameterized `isClassOf Coll<Int>`
// is true only when the subclass reuses the base's letter: the inherited
// implements string `Coll<E>` is substituted with the object's own bindings
// only (TypeExecutor_Instanceof.cpp / ObjectInstanceHelper.cpp).
// Design element: MYT-573 bases -> subclasses should reuse the base's letter.
// Tripwire: line 2 flips to `true` when inherited interface args are
// substituted through the extends chain.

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
// false
// true
// 2
