// MYT-738: a Bool object has no operator that a bool lacks.
import * from "../../lib/primitives/Bool.mt";
Bool a = new Bool(true);
print(a * 2);
