// MYT-738: two Bool objects have no sum, as two bools have none. This compiled
// to a call of an add() that Bool does not have.
import * from "../../lib/primitives/Bool.mt";
Bool a = new Bool(true);
Bool b = new Bool(false);
print(a + b);
