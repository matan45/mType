// MYT-738: a bool and a Bool object have no sum either.
import * from "../../lib/primitives/Bool.mt";
function both(bool a, Bool b): string { return "" + (a + b); }
print(both(true, new Bool(false)));
