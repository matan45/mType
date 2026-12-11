// MYT-624: a nullable box assigned to a primitive is a compile error (the
// auto-unbox of a null failed at run time). A primitive cannot be declared
// `?`, so the message only advises a null check.
import * from "../../lib/primitives/Int.mt";

function maybe(bool some): Int? {
    if (some) { return new Int(1); }
    return null;
}

class Holder {
    public Int? opt;
    public Int must;
    public constructor() { this.opt = null; this.must = new Int(0); }
    public function get(): Int? { return this.opt; }
}

int v = maybe(true);
print("should not compile");

// Expected error: Cannot assign nullable value to non-nullable type 'int'. Add a null check first.
