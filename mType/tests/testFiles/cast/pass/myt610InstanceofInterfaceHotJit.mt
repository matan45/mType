// MYT-610 / MYT-608: compiled code answers isClassOf and casts with the
// interpreter's rule. `isH` and `asH` are JIT-compiled after 100 calls. The
// JIT used to walk raw class names only for isClassOf (an interface target
// was always false) and to pass every object cast through unchecked.
import * from "../../lib/exceptions/Exception.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

interface IHolder<U> {
    function get(): U;
}

class Base<U> implements IHolder<U> {
    public U val;
    public constructor(U val) { this.val = val; }
    public function get(): U { return this.val; }
}

class NumBase extends Base<Num> {
    public constructor(Num n) : super(n) {}
}

function isH(Object o): bool {
    return o isClassOf IHolder<Num>;
}

function asH(Object o): IHolder<Tag> {
    return (IHolder<Tag>) o;
}

Object nb = new NumBase(new Num(1));
Object tag = new Tag();
int hits = 0;
for (int r = 0; r < 300; r = r + 1) {
    if (isH(nb)) { hits = hits + 1; }
    if (isH(tag)) { hits = hits + 100; }
}
print(hits);

int failed = 0;
for (int r = 0; r < 300; r = r + 1) {
    try {
        if (asH(nb) != null) { failed = failed + 1000; }
    } catch (Exception e) {
        failed = failed + 1;
    }
}
print(failed);

// Expected output:
// 300
// 300
