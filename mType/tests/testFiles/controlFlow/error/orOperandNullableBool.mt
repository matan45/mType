// After `b != null ||` the right operand runs only when b is null.
import * from "../../lib/primitives/Bool.mt";

function known(Bool? b): bool { return b != null || b; }

print(known(null));
