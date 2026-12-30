// A Bool? may be null, which is neither true nor false.
import * from "../../lib/primitives/Bool.mt";

function find(bool known): Bool? {
    if (known) { return true; }
    return null;
}

if (find(false)) {
    print("found");
}
