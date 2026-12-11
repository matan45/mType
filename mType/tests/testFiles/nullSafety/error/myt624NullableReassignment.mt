// MYT-624: a nullable value assigned to an existing variable declared without
// `?` is a compile error.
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

Int b = new Int(1);
Int? a = maybe(false);
b = a;
print("should not compile");

// Expected error: Cannot assign nullable value to non-nullable type 'Int'
