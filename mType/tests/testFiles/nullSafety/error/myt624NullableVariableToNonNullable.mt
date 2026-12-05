// MYT-624: a nullable variable assigned to a declaration without `?` is a
// compile error. Only a literal null was rejected; this compiled and failed
// at the first use of `b`.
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

Int? a = maybe(false);
Int b = a;
print("should not compile");

// Expected error: Cannot assign nullable value to non-nullable type 'Int'
